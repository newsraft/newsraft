#include <string.h>
#include "newsraft.h"

static const struct {
	const char *type;
	const char *size;
	const char *duration;
	const wchar_t *suffix;
} cases[] = {
	{NULL,        NULL,         NULL,   L""},
	{"video/mp4", NULL,         NULL,   L" (type: video/mp4)"},
	{NULL,        "42",         NULL,   L" (size: 42 bytes)"},
	{NULL,        "1100",       NULL,   L" (size: 1.1 KB)"},
	{NULL,        "1100000",    NULL,   L" (size: 1.1 MB)"},
	{NULL,        "1100000000", NULL,   L" (size: 1.10 GB)"},
	{NULL,        NULL,         "89",   L" (duration: 89 seconds)"},
	{NULL,        NULL,         "90",   L" (duration: 1.5 minutes)"},
	{NULL,        NULL,         "4000", L" (duration: 1.1 hours)"},
	{"video/mp4", "2048",       "180",  L" (type: video/mp4, size: 2.0 KB, duration: 3.0 minutes)"},
	{NULL,        "2048",       "180",  L" (size: 2.0 KB, duration: 3.0 minutes)"},
	{NULL,        "0",          "0",    L""},
	{NULL,        "-1",         "-1",   L""},
	{NULL,        "x",          "90",   L" (duration: 1.5 minutes)"},
	{NULL,        "42",         "y",    L" (size: 42 bytes)"},
	{"video/mp4", "x",          "y",    L" (type: video/mp4)"},
	{NULL,        "x",          "y",    L""},
};

bool
newsraft_test(void)
{
	NEWSRAFT_ASSERT(set_cfg_string(NULL, CFG_ITEM_CONTENT_LINK_FORMAT, "%l", 2));
	for (size_t i = 0; i < LENGTH(cases); ++i) {
		struct link link = {.url = crtas("https://example.org/spoorloos", strlen("https://example.org/spoorloos"))};
		if (cases[i].type) link.type = crtas(cases[i].type, strlen(cases[i].type));
		if (cases[i].size) link.size = crtas(cases[i].size, strlen(cases[i].size));
		if (cases[i].duration) link.duration = crtas(cases[i].duration, strlen(cases[i].duration));
		struct links_list links = {.ptr = &link, .len = 1};
		struct wstring *expected = convert_string_to_wstring(link.url);
		wcatas(expected, cases[i].suffix, wcslen(cases[i].suffix));
		struct wstring *actual = generate_link_list_wstring_for_pager(NULL, &links);
		if (wcscmp(actual->ptr, expected->ptr) != 0) {
			fprintf(stderr, "Case %zu: expected [%ls], got [%ls]\n", i, expected->ptr, actual->ptr);
			abort();
		}
		free_wstring(expected);
		free_wstring(actual);
		free_string(link.url);
		free_string(link.type);
		free_string(link.size);
		free_string(link.duration);
	}
	struct link empty = {0};
	struct links_list links = {.ptr = &empty, .len = 1};
	struct wstring *actual = generate_link_list_wstring_for_pager(NULL, &links);
	NEWSRAFT_ASSERT(actual->len == 0);
	free_wstring(actual);
	free_config();
	return true;
}
