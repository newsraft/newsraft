#include <string.h>
#include "insert_feed/insert_feed.h"

bool
delete_excess_items(struct feed_entry *feed, int64_t limit)
{
	INFO("Deleting excess items...");
	return db_run(db_stmt(NULL, "DELETE FROM items WHERE rowid IN "
		"(SELECT rowid FROM items WHERE feed_url=%U ORDER BY publication_date DESC, update_date DESC, download_date DESC, rowid DESC LIMIT -1 OFFSET %l)%s%s",
		feed->url, limit,
		get_cfg_bool(&feed->cfg, CFG_ITEM_LIMIT_UNREAD) ? "" : " AND unread=0",
		get_cfg_bool(&feed->cfg, CFG_ITEM_LIMIT_IMPORTANT) ? "" : " AND important=0"));
}

static inline bool
db_insert_item(struct feed_entry *feed, struct getfeed_item *item, int64_t rowid)
{
	sqlite3_stmt *s;

	if (rowid == -1) {
		s = db_stmt(NULL,
			"INSERT INTO items("
				"feed_url,"
				"guid,"
				"title,"
				"link,"
				"content,"
				"attachments,"
				"persons,"
				"extras,"
				"download_date,"
				"publication_date,"
				"update_date,"
				"unread"
			") VALUES(?,?,?,?,?,?,?,?,?,?,?,?)"
		);
	} else {
		s = db_stmt(NULL,
			"UPDATE items SET "
				"feed_url=?,"
				"guid=?,"
				"title=?,"
				"link=?,"
				"content=?,"
				"attachments=?,"
				"persons=?,"
				"extras=?,"
				"download_date=?,"
				"publication_date=?,"
				"update_date=?%s"
			" WHERE rowid=?",
			get_cfg_bool(&feed->cfg, CFG_MARK_ITEM_UNREAD_ON_CHANGE) ? ",unread=1" : ""
		);
	}
	if (!s) {
		FAIL("Failed to prepare item insertion/update statement!");
		return false;
	}

	db_bind_feed_url(s,   1 + ITEM_COLUMN_FEED_URL,         feed->url);
	db_bind_string(s,     1 + ITEM_COLUMN_GUID,             item->guid);
	db_bind_string(s,     1 + ITEM_COLUMN_TITLE,            item->title);
	db_bind_string(s,     1 + ITEM_COLUMN_LINK,             STRING_IS_EMPTY(item->link) && item->guid_is_link ? item->guid : item->link);
	db_bind_string(s,     1 + ITEM_COLUMN_CONTENT,          item->content);
	db_bind_string(s,     1 + ITEM_COLUMN_ATTACHMENTS,      item->attachments);
	db_bind_string(s,     1 + ITEM_COLUMN_PERSONS,          item->persons);
	db_bind_string(s,     1 + ITEM_COLUMN_EXTRAS,           item->extras);
	sqlite3_bind_int64(s, 1 + ITEM_COLUMN_DOWNLOAD_DATE,    feed->update_date);
	sqlite3_bind_int64(s, 1 + ITEM_COLUMN_PUBLICATION_DATE, item->publication_date);
	sqlite3_bind_int64(s, 1 + ITEM_COLUMN_UPDATE_DATE,      item->update_date);
	if (rowid == -1) {
		sqlite3_bind_int(s, 1 + ITEM_COLUMN_UNREAD, get_cfg_bool(&feed->cfg, CFG_READ_ON_ARRIVAL) ? 0 : 1);
	} else {
		sqlite3_bind_int64(s, 2 + ITEM_COLUMN_UPDATE_DATE, rowid);
	}

	return db_run(s);
}

bool
insert_item_data(struct feed_entry *feed, struct getfeed_item *item)
{
	// Create guid if it was not set.
	if (STRING_IS_EMPTY(item->guid)) {
		if (!STRING_IS_EMPTY(item->link)) {
			cpyss(&item->guid, item->link);
		} else if (!STRING_IS_EMPTY(item->title)) {
			cpyss(&item->guid, item->title);
		} else if (!STRING_IS_EMPTY(item->content)) {
			newsraft_simple_hash(&item->guid, item->content->ptr);
		} else {
			WARN("Couldn't generate GUID for the item!");
			return true; // Probably this item is just empty. Ignore it.
		}
	}

	// Before trying to write some item to the database we have to check if this
	// item is duplicate or not.
	sqlite3_stmt *s = db_stmt(NULL, "SELECT rowid,content FROM items WHERE feed_url=%U AND guid=%S LIMIT 1", feed->url, item->guid);
	if (!s) {
		FAIL("Failed to prepare SELECT statement for searching item duplicate by guid!");
		return false;
	}

	int64_t item_rowid = -1;
	if (sqlite3_step(s) == SQLITE_ROW) {
		const char *content = (char *)sqlite3_column_text(s, 1);
		if (((content == NULL) && (item->content == NULL))
			|| ((content != NULL) && (item->content != NULL)
				&& (strcmp(content, item->content->ptr) == 0)))
		{
			sqlite3_finalize(s);
			return true;
		}
		item_rowid = sqlite3_column_int64(s, 0);
	}

	sqlite3_finalize(s);

	return db_insert_item(feed, item, item_rowid);
}
