#include <string.h>
#include "newsraft.h"

bool
newsraft_test(void)
{
	const char *titles[] = {"Coraline", "James and the Giant Peach"};
	struct string *str = crtes(0);
	char expected[1024] = "";
	for (size_t round = 0; round < 2; ++round) {
		for (size_t i = 0; i < LENGTH(titles); ++i) {
			catas(str, titles[i], strlen(titles[i]));
			strcat(expected, titles[i]);
			NEWSRAFT_ASSERT(str->len == strlen(expected));
			NEWSRAFT_ASSERT(str->lim >= str->len);
			NEWSRAFT_ASSERT(str->ptr[str->len] == '\0');
			NEWSRAFT_ASSERT(strcmp(str->ptr, expected) == 0);
		}
	}
	catas(str, NULL, 0);
	catas(str, "ParaNorman", 0);
	NEWSRAFT_ASSERT(str->len == strlen(expected));
	NEWSRAFT_ASSERT(strcmp(str->ptr, expected) == 0);
	free_string(str);
	return true;
}
