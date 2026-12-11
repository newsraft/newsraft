#include "newsraft.h"

sqlite3_stmt *
db_find_item_by_rowid(int64_t rowid)
{
	INFO("Looking for item with rowid %" PRId64 "...", rowid);
	sqlite3_stmt *res = db_stmt(NULL, "SELECT * FROM items WHERE rowid=%l LIMIT 1", rowid);
	if (!res) {
		return NULL;
	}
	if (sqlite3_step(res) != SQLITE_ROW) {
		WARN("Item with rowid %" PRId64 " is not found!", rowid);
		sqlite3_finalize(res);
		return NULL;
	}
	INFO("Item with rowid %" PRId64 " is found.", rowid);
	return res;
}

static inline bool
db_set_item_int(const char *column, int value, int64_t rowid)
{
	INFO("Setting %s of item %" PRId64 " to %d", column, rowid, value);
	return db_run(db_stmt(NULL, "UPDATE items SET %s=%d WHERE rowid=%l", column, value, rowid));
}

bool
db_mark_item_read(int64_t rowid, bool status)
{
	return db_set_item_int("unread", status ? 0 : 1, rowid);
}

bool
db_mark_item_important(int64_t rowid, bool status)
{
	return db_set_item_int("important", status ? 1 : 0, rowid);
}

int64_t
db_count_items(struct feed_entry **feeds, size_t feeds_count, bool count_only_unread)
{
	int64_t count = 0;
	struct string *cond = generate_items_search_condition(feeds, feeds_count);
	if (feeds_count == 0 || cond == NULL) {
		goto error;
	}
	const char *error = "unknown error";
	sqlite3_stmt *res = db_stmt(&error, "SELECT COUNT(*) FROM items WHERE %s%s", cond->ptr, count_only_unread ? " AND unread=1" : "");
	if (!res) {
		if (feeds_count == 1) {
			str_appendf((*feeds)->errors, "Failed to prepare statement, %s: %s\n", error, cond->ptr);
		}
		goto error;
	}
	for (size_t i = 0; i < feeds_count; ++i) {
		db_bind_feed_url(res, i + 1, feeds[i]->url);
	}
	if (sqlite3_step(res) == SQLITE_ROW) {
		count = sqlite3_column_int64(res, 0);
	} else {
		FAIL("sqlite3_step() in db_count_items() has failed!");
	}
	sqlite3_finalize(res);
error:
	free_string(cond);
	return count > 0 ? count : 0;
}

bool
db_change_unread_status_of_all_items_in_feeds(struct feed_entry **feeds, size_t feeds_count, bool unread)
{
	return feeds_count == 0 || db_run(db_stmt(NULL, "UPDATE items SET unread=%d WHERE feed_url IN (%F)", (int)unread, feeds, feeds_count));
}
