#include <string.h>
#include "newsraft.h"

static const struct {
	const char *html;
	size_t count;
	const wchar_t *lines[3];
} cases[] = {
	{
		"<ul><li><p>The Elephant Man</p></li><li><p>In Bruges</p></li></ul>",
		3,
		{
			L"*   The Elephant Man",
			L"",
			L"*   In Bruges"
		}
	},
	{
		"<ol><li><p>Spoorloos</p></li><li><p>Ben-Hur</p></li></ol>",
		3,
		{
			L"1.  Spoorloos",
			L"",
			L"2.  Ben-Hur"
		}
	},
	{
		"<ol start='1995'><li><p>Safe</p></li></ol>",
		1,
		{
			L"1995.  Safe"
		}
	},
	{
		"<p>Life of Pi</p><p>Shot Caller</p>",
		3,
		{
			L"Life of Pi",
			L"",
			L"Shot Caller"
		}
	},
};

bool
newsraft_test(void)
{
	for (size_t i = 0; i < LENGTH(cases); ++i) {
		struct render_blocks_list blocks = {0};
		struct render_result result = {0};
		NEWSRAFT_ASSERT(add_render_block(&blocks, cases[i].html, strlen(cases[i].html), TEXT_HTML, true));
		NEWSRAFT_ASSERT(render_data(NULL, &result, &blocks, 80));
		if (result.lines_len != cases[i].count) {
			fprintf(stderr, "Case %zu: expected %zu lines, got %zu\n", i, cases[i].count, result.lines_len);
			abort();
		}
		for (size_t j = 0; j < cases[i].count; ++j) {
			if (wcscmp(result.lines[j].ws->ptr, cases[i].lines[j]) != 0) {
				fprintf(stderr, "Case %zu, line %zu: expected [%ls], got [%ls]\n", i, j, cases[i].lines[j], result.lines[j].ws->ptr);
				abort();
			}
		}
		free_render_result(&result);
		free_render_blocks(&blocks);
	}
	free_config();
	return true;
}
