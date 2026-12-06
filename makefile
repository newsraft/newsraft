.POSIX:
.PHONY: all clean install install-newsraft install-man install-icon install-desktop install-examples uninstall uninstall-newsraft uninstall-man uninstall-icon uninstall-desktop uninstall-examples check gperf man html sloc cppcheck clang-tidy

CC            = cc
CFLAGS        = -Wall -Wextra -Werror=implicit-function-declaration -O3
LDFLAGS       =
CURL_CFLAGS   = `pkg-config --cflags libcurl  2>/dev/null`
CURL_LIBS     = `pkg-config --libs   libcurl  2>/dev/null || echo '-lcurl'`
EXPAT_CFLAGS  = `pkg-config --cflags expat    2>/dev/null`
EXPAT_LIBS    = `pkg-config --libs   expat    2>/dev/null || echo '-lexpat'`
GUMBO_CFLAGS  = `pkg-config --cflags gumbo    2>/dev/null`
GUMBO_LIBS    = `pkg-config --libs   gumbo    2>/dev/null || echo '-lgumbo'`
SQLITE_CFLAGS = `pkg-config --cflags sqlite3  2>/dev/null`
SQLITE_LIBS   = `pkg-config --libs   sqlite3  2>/dev/null || echo '-lsqlite3'`
PTHREAD_LIBS  = -lpthread
# for static linking
#LDFLAGS       = -static
#CURL_LIBS     = -lcurl -lbrotlidec -lbrotlienc -lbrotlicommon -lssl -lcrypto -lnghttp2 -lz
AUXCFLAGS     = $(CURL_CFLAGS) $(EXPAT_CFLAGS) $(GUMBO_CFLAGS) $(SQLITE_CFLAGS)
FEATURECFLAGS = -D_DEFAULT_SOURCE -D_GNU_SOURCE -D_BSD_SOURCE -D_DARWIN_C_SOURCE
LDLIBS        = $(CURL_LIBS) $(EXPAT_LIBS) $(GUMBO_LIBS) $(SQLITE_LIBS) $(PTHREAD_LIBS)
DESTDIR       =
PREFIX        = /usr/local
BINDIR        = $(PREFIX)/bin
MANDIR        = $(PREFIX)/share/man
ICONSDIR      = $(PREFIX)/share/icons/hicolor/scalable/apps
DESKTOPDIR    = $(PREFIX)/share/applications
EXAMPLES_DIR  = $(PREFIX)/share/newsraft/examples

all: newsraft

clean:
	rm -rf newsraft newsraft-test newsraft-test-log newsraft-test-feeds libnewsraft.so flog vlog

install: install-newsraft install-man install-icon install-desktop install-examples

install-newsraft:
	mkdir -p $(DESTDIR)$(BINDIR)
	install -m755 newsraft $(DESTDIR)$(BINDIR)/.

install-man:
	mkdir -p $(DESTDIR)$(MANDIR)/man1
	install -m644 doc/newsraft.1 $(DESTDIR)$(MANDIR)/man1/.

install-icon:
	mkdir -p $(DESTDIR)$(ICONSDIR)
	install -m644 doc/newsraft.svg $(DESTDIR)$(ICONSDIR)/.

install-desktop:
	mkdir -p $(DESTDIR)$(DESKTOPDIR)
	install -m644 doc/newsraft.desktop $(DESTDIR)$(DESKTOPDIR)/.

install-examples:
	mkdir -p $(DESTDIR)$(EXAMPLES_DIR)
	install -m644 doc/examples/feeds $(DESTDIR)$(EXAMPLES_DIR)/.
	install -m644 doc/examples/config $(DESTDIR)$(EXAMPLES_DIR)/.

uninstall: uninstall-newsraft uninstall-man uninstall-icon uninstall-desktop uninstall-examples

uninstall-newsraft:
	rm -rf $(DESTDIR)$(BINDIR)/newsraft

uninstall-man:
	rm -rf $(DESTDIR)$(MANDIR)/man1/newsraft.1

uninstall-icon:
	rm -rf $(DESTDIR)$(ICONSDIR)/newsraft.svg

uninstall-desktop:
	rm -rf $(DESTDIR)$(DESKTOPDIR)/newsraft.desktop

uninstall-examples:
	rm -rf $(DESTDIR)$(PREFIX)/share/newsraft/

newsraft:
	$(CC) -std=c99 $(CFLAGS) $(AUXCFLAGS) $(FEATURECFLAGS) -Isrc $(LDFLAGS) -o $@ src/newsraft.c $(LDLIBS)

libnewsraft.so:
	$(CC) -std=c99 -shared $(CFLAGS) $(AUXCFLAGS) $(FEATURECFLAGS) -Isrc $(LDFLAGS) -o $@ src/newsraft.c $(LDLIBS)

test-program:
	$(CC) -std=c99 $(CFLAGS) $(AUXCFLAGS) $(FEATURECFLAGS) -Isrc -o newsraft-test tests/main.c $(TEST_FILE) -L. -lnewsraft $(SQLITE_LIBS)

check:
	./tests/run-check.sh

gperf:
	gperf -m 1000 -I -t -F ,0,NULL,NULL < src/parse_xml/gperf-data.in > src/parse_xml/gperf-data.c

man:
	scdoc < doc/newsraft.scd > doc/newsraft.1

html:
	mandoc -T html ./doc/newsraft.1 > doc/newsraft.html
	sed -i 's/<body>/<body style="color: #BBB; background: #111; width: 100vmin; margin-left: auto; margin-right: auto;">/' doc/newsraft.html

sloc:
	find src -name '*.[ch]' -exec awk NF {} + | wc -l

cppcheck:
	find src -name "*.c" -exec cppcheck -q --enable=warning,performance,portability '{}' ';'

clang-tidy:
	clang-tidy --checks='-clang-analyzer-security.insecureAPI.*' $$(find src -name '*.c') -- $(FEATURECFLAGS) -Isrc

compile_commands.json: clean
	bear -- $(MAKE)
