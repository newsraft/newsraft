#include "insert_feed/insert_feed.h"

bool
insert_feed_data(const struct feed_entry *feed_entry, struct getfeed_feed *feed)
{
	return db_run(db_stmt(NULL,
		"INSERT OR REPLACE INTO feeds("
			"feed_url,"
			"title,"
			"link,"
			"content,"
			"attachments,"
			"persons,"
			"extras,"
			"download_date,"
			"update_date,"
			"time_to_live,"
			"http_header_etag,"
			"http_header_last_modified,"
			"http_header_expires"
		") VALUES(%U,%S,%S,%S,%S,%S,%S,%l,%l,%l,%S,%l,%l)",
		feed_entry->url,
		feed->title,
		feed->link,
		feed->content,
		feed->attachments,
		feed->persons,
		feed->extras,
		feed_entry->update_date,
		feed_entry->update_date,
		feed->time_to_live,
		feed->http_header_etag,
		feed->http_header_last_modified,
		feed->http_header_expires
	));
}
