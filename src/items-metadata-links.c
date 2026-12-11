#include <string.h>
#include <curl/curl.h>
#include "newsraft.h"

static inline bool
add_display_size(struct string *dest, const char *prefix, const char *name, const char *value)
{
	float size = -1;
	if (sscanf(value, "%f", &size) != 1 || size < 0) {
		FAIL("Failed to convert \"%s\" to size number!", value);
		return false;
	}
	if (size < 1100) {
		str_appendf(dest, "%s%s: %.0f bytes", prefix, name, size);
	} else if (size < 1100000) {
		str_appendf(dest, "%s%s: %.1f KB", prefix, name, size / 1000);
	} else if (size < 1100000000) {
		str_appendf(dest, "%s%s: %.1f MB", prefix, name, size / 1000000);
	} else {
		str_appendf(dest, "%s%s: %.2f GB", prefix, name, size / 1000000000);
	}
	return true;
}

static inline bool
add_display_duration(struct string *dest, const char *prefix, const char *name, const char *value)
{
	float duration = -1;
	if (sscanf(value, "%f", &duration) != 1 || duration < 0) {
		FAIL("Failed to convert \"%s\" to duration number!", value);
		return false;
	}
	if (duration < 90) {
		str_appendf(dest, "%s%s: %.0f seconds", prefix, name, duration);
	} else if (duration < 4000) {
		str_appendf(dest, "%s%s: %.1f minutes", prefix, name, duration / 60);
	} else {
		str_appendf(dest, "%s%s: %.1f hours", prefix, name, duration / 3600);
	}
	return true;
}

// See tests/complete_url.c to understand what it takes in and spews out.
struct string *
complete_url(const char *base, const char *rel)
{
	if (base == NULL || rel == NULL) {
		return NULL;
	}
	// Don't complete links with protocol scheme
	// Don't complete telephone links
	// Don't complete email links
	if (strstr(rel, "://") || strstr(rel, "tel:") == rel || strstr(rel, "mailto:") == rel) {
		return crtas(rel, strlen(rel));
	}
	CURLU *link = curl_url();
	if (!link) {
		return NULL;
	}
	char *new_url = NULL;
	struct string *complete = NULL;
	if (curl_url_set(link, CURLUPART_URL, base, 0) == CURLUE_OK
		&& curl_url_set(link, CURLUPART_URL, rel, 0) == CURLUE_OK
		&& curl_url_get(link, CURLUPART_URL, &new_url, 0) == CURLUE_OK
		&& new_url)
	{
		complete = crtas(new_url, strlen(new_url));
	}
	curl_free(new_url);
	curl_url_cleanup(link);
	return complete;
}

// Returns link index in the links list.
int64_t
add_url_to_links_list(struct links_list *links, const char *url, size_t url_len)
{
	struct string *full_url = NULL;
	if (links->len > 0) {
		full_url = complete_url(links->ptr[0].url->ptr, url);
		if (full_url != NULL) {
			url = full_url->ptr;
			url_len = full_url->len;
		}
	}

	for (int64_t i = 0; i < (int64_t)links->len; ++i) {
		if (url_len == links->ptr[i].url->len && strncmp(url, links->ptr[i].url->ptr, url_len) == 0) {
			free_string(full_url);
			return i; // Don't add duplicate.
		}
	}

	int64_t index = (links->len)++;
	links->ptr = newsraft_realloc(links->ptr, sizeof(struct link) * (links->len + 1));
	memset(&links->ptr[index], 0, sizeof(struct link));
	cpyas(&links->ptr[index].url, url, url_len);

	free_string(full_url);

	return index;
}

static void
free_contents_of_link(const struct link *link)
{
	free_string(link->url);
	free_string(link->type);
	free_string(link->size);
	free_string(link->duration);
}

static inline void
add_another_link_to_trim_link_list(struct links_list *links, const struct link *link)
{
	if (STRING_IS_EMPTY(link->url)) {
		free_contents_of_link(link);
		return; // Ignore empty links
	}
	for (int64_t i = 0; i < (int64_t)links->len; ++i) {
		if (strcmp(link->url->ptr, links->ptr[i].url->ptr) == 0) {
			free_contents_of_link(link);
			return; // Don't add duplicate
		}
	}
	links->ptr = newsraft_realloc(links->ptr, sizeof(*links->ptr) * (links->len + 1));
	links->ptr[links->len++] = *link;
}

void
add_item_attachments_to_links_list(struct links_list *links, sqlite3_stmt *res)
{
	const char *text = (const char *)sqlite3_column_text(res, ITEM_COLUMN_ATTACHMENTS);
	if (text == NULL) {
		return; // It is not an error because this item simply does not have attachments set.
	}
	struct deserialize_stream *s = open_deserialize_stream(text);
	struct link another_link = {0};
	const struct string *entry = get_next_entry_from_deserialize_stream(s);
	while (entry != NULL) {
		if (strcmp(entry->ptr, "^") == 0) {
			add_another_link_to_trim_link_list(links, &another_link);
			memset(&another_link, 0, sizeof(struct link));
		} else if (strncmp(entry->ptr, "url=", 4) == 0) {
			cpyas(&another_link.url, entry->ptr + 4, entry->len - 4);
		} else if (strncmp(entry->ptr, "type=", 5) == 0) {
			cpyas(&another_link.type, entry->ptr + 5, entry->len - 5);
		} else if (strncmp(entry->ptr, "size=", 5) == 0) {
			cpyas(&another_link.size, entry->ptr + 5, entry->len - 5);
		} else if (strncmp(entry->ptr, "duration=", 9) == 0) {
			cpyas(&another_link.duration, entry->ptr + 9, entry->len - 9);
		}
		entry = get_next_entry_from_deserialize_stream(s);
	}
	add_another_link_to_trim_link_list(links, &another_link);
	close_deserialize_stream(s);
}

struct wstring *
generate_link_list_wstring_for_pager(struct config_context **ctx, const struct links_list *links)
{
	struct wstring *list = wcrtes(200);
	struct wstring *fmt_out = wcrtes(200);
	struct string *str = crtes(200);
	const struct wstring *link_fmt = get_cfg_wstring(ctx, CFG_ITEM_CONTENT_LINK_FORMAT);
	for (size_t i = 0; i < links->len; ++i) {
		if (STRING_IS_EMPTY(links->ptr[i].url)) {
			continue;
		}
		cpyss(&str, links->ptr[i].url);
		bool in_parens = false;

		if (!STRING_IS_EMPTY(links->ptr[i].type)) {
			catas(str, " (type: ", 8);
			catss(str, links->ptr[i].type);
			in_parens = true;
		}

		if (!STRING_IS_EMPTY(links->ptr[i].size) && strcmp(links->ptr[i].size->ptr, "0") != 0) {
			in_parens |= add_display_size(str, in_parens ? ", " : " (", "size", links->ptr[i].size->ptr);
		}

		if (!STRING_IS_EMPTY(links->ptr[i].duration) && strcmp(links->ptr[i].duration->ptr, "0") != 0) {
			in_parens |= add_display_duration(str, in_parens ? ", " : " (", "duration", links->ptr[i].duration->ptr);
		}

		if (in_parens) {
			catcs(str, ')');
		}

		struct format_arg link_fmt_args[] = {
			{L'i',  L'd',  {.i = i + 1   }},
			{L'l',  L's',  {.s = str->ptr}},
			{L'\0', L'\0', {.i = 0       }}, // terminator
		};
		do_format(fmt_out, link_fmt->ptr, link_fmt_args);
		wcatss(list, fmt_out);
	}
	free_wstring(fmt_out);
	free_string(str);
	return list;
}
