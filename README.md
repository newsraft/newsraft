### Description

Newsraft is a [feed reader](https://en.wikipedia.org/wiki/News_aggregator) with
text-based user interface. It's greatly inspired by
[Newsboat](https://www.newsboat.org) and is its lightweight counterpart

![Newsraft in action](doc/newsraft.png)

### Features

* Parallel downloads
* Section-based feeds grouping
* Open any link in any program
* [Filter news with SQL conditions](https://newsraft.codeberg.page/#item-rule_(*))
* View news from all feeds with explore mode (tab)
* [Automatic updates for feeds and sections](https://newsraft.codeberg.page/#reload-period_(*))
* Per-feed/per-section settings and key bindings
* Assign multiple actions to key bindings
* Text search by news titles and content
* View news content interactively
* Sort menus by your most desired parameters
* Detailed error reports on failed updates
* Scripted feeds (read from command output)
* [Support for practically all feed formats](https://newsraft.codeberg.page/#FORMATS_SUPPORT)
* Import/export OPML
* Come try segfault me, baby ;)

Check out [comparison of Newsraft and Newsboat](https://codeberg.org/newsraft/newsraft/src/branch/main/doc/comparison-newsboat.md)

### Dependencies

* [curl](https://curl.se) >= `7.87.0`
* [expat](https://github.com/libexpat/libexpat) >= `2.4.8`
* [gumbo-parser](https://codeberg.org/gumbo-parser/gumbo-parser) >= `0.11.0`
* [sqlite](https://www.sqlite.org) >= `3.38.0`

Build-time: C99 compiler, POSIX make

If you want to change sources: [gperf](https://www.gnu.org/software/gperf), [scdoc](https://git.sr.ht/~sircmpwn/scdoc), [mandoc](https://mandoc.bsd.lv)

### Install

[![Packaging status from Repology](https://repology.org/badge/vertical-allrepos/newsraft.svg?columns=4)](https://repology.org/project/newsraft/versions)

### Build

```
make
```
```
make install
```

More details: [doc/build-instructions.md](https://codeberg.org/newsraft/newsraft/src/branch/main/doc/build-instructions.md)

### Learn more

* `man newsraft`
* [newsraft.codeberg.page](https://newsraft.codeberg.page)
* [doc/examples](https://codeberg.org/newsraft/newsraft/src/branch/main/doc/examples)
* **#newsraft** at [libera.chat](https://libera.chat)

### Contribute

* Reporting bugs: [doc/contributing-report.md](https://codeberg.org/newsraft/newsraft/src/branch/main/doc/contributing-report.md)
* Making changes: [doc/contributing-change.md](https://codeberg.org/newsraft/newsraft/src/branch/main/doc/contributing-change.md)

### FAQ

<details>
	<summary>Why it's called Newsraft?</summary>
	This is a rip-off of <a href="https://www.newsboat.org">Newsboat</a>, replacing "boat" with "raft" to emphasize a smaller codebase
</details>

<details>
	<summary>Why a raccoon in Newsraft's logo?</summary>
	Because he's <a href="https://www.youtube.com/watch?v=OtrIDFyVt5M">cute</a>, dummy. His name is Malin
</details>

<details>
	<summary>How do I bind mpv to run in the background?</summary>
	<pre>bind m exec-quiet setsid mpv --terminal=no "%l" &amp;</pre>
</details>

<details>
	<summary>How do I filter out things I don't want to see in my feed?</summary>
	<pre>http://youtube.com/feeds/videos.xml?channel_id=abc < item-rule link NOT LIKE '%youtube.com/shorts/%'</pre>
	<pre>http://youtube.com/feeds/videos.xml?channel_id=xyz < item-rule NOT (title LIKE '%(sped up)%' OR title LIKE '%(slowed)%')</pre>
	More about <code>item-rule</code> in the man page: https://newsraft.codeberg.page
</details>

<details>
	<summary>Can I alter feed's content before Newsraft processes it?</summary>
	Yes, you can do practically anything before Newsraft takes over. It's done
	via shell interlayer: any shell command in between of <code>$(</code>
	and <code>)</code> will be executed on reload and its standard output will
	be taken for a feed content. Here are examples of such feeds:<br><br>
	<pre>$(gemget -sq gemini://example.org/feed.xml) "Simple blog"</pre>
	<pre>$($HOME/bin/html2rss http://example.org/index.html) "Local news"</pre>
</details>

<details>
	<summary>Why some of my feeds are lagging behind the upstream website even after updating?</summary>
	Some web servers ask Newsraft to withhold content to reduce network load. Newsraft fulfills these web server wishes by default. There are settings to disable Newsraft's respect for web servers and make it a bad boy, if you are that kind of person
</details>

<details>
	<summary>I get a lot of getaddrinfo() thread failed to start errors. What do I do?</summary>
	Usually it happens because your setup can't handle many concurrent DNS resolves (musl is notorious for this). Try reducing value of <code>download-max-connections</code> setting
</details>

<details>
	<summary>What do I do with my +100 GB database?</summary>
	<ul>
		<li>Try using <code>newsraft -e purge-abandoned</code> it deletes data for feeds you're no longer subscribed to</li>
		<li>Set capacity limit on some of your heavy feeds via <a href="https://newsraft.codeberg.page/#item-limit_(*)">item-limit</a> setting</li>
	</ul>
</details>

<details>
	<summary>Where's the changelog?</summary>
	<a href="https://codeberg.org/newsraft/newsraft/src/branch/main/doc/changes.md">doc/changes.md</a>
</details>

<details>
	<summary>Why ISC license?</summary>
	It's <a href="https://codeberg.org/newsraft/newsraft/src/branch/main/doc/license.txt">ISC</a> because its text was the shortest I could find at the time
</details>
