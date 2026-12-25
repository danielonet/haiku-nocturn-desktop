/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the logic of Nocturne Settings that needs no window: how the output of pkgman is read
// for the install progress, and which files are pictures: `make test`, then ./SettingsTest.


#include "InstallOutput.h"
#include "OptionalApps.h"
#include "SettingsActions.h"
#include "SettingsDefs.h"

#include "NocturneTest.h"


// What the install job does with the output of pkgman: the lines it would show.
static std::vector<BString>
ReadLines(const char* output)
{
	std::vector<BString> lines;
	BString line;
	int32 escape = 0;
	for (const char* p = output;; p++) {
		int character = *p == '\0' ? EOF : static_cast<unsigned char>(*p);
		if (FeedInstallOutput(character, escape, line)) {
			if (line.Trim().Length() > 0)
				lines.push_back(line);
			line = "";
		}
		if (character == EOF)
			break;
	}
	return lines;
}


static void
TestFeedOutput()
{
	std::vector<BString> lines = ReadLines("one\ntwo\r\nthree");
	NOCTURNE_CHECK(lines.size() == 3);
	NOCTURNE_CHECK_STRING(lines[0].String(), "one");
	NOCTURNE_CHECK_STRING(lines[2].String(), "three");

	// progress redraws with carriage returns
	lines = ReadLines("10%\r20%\r30%\n");
	NOCTURNE_CHECK(lines.size() == 3);
	NOCTURNE_CHECK_STRING(lines[1].String(), "20%");

	// color and cursor sequences are dropped
	lines = ReadLines("\x1b[32mDownloading\x1b[0m 45%\x1b[K\n");
	NOCTURNE_CHECK(lines.size() == 1);
	NOCTURNE_CHECK_STRING(lines[0].String(), "Downloading 45%");

	// an ESC that does not open a sequence swallows the next character only
	lines = ReadLines("a\x1bxb\n");
	NOCTURNE_CHECK(lines.size() == 1);
	NOCTURNE_CHECK_STRING(lines[0].String(), "ab");

	NOCTURNE_CHECK(ReadLines("").empty());
	NOCTURNE_CHECK(ReadLines("\n\r\n   \n").empty());

	int32 escape = 0;
	BString line;
	NOCTURNE_CHECK(!FeedInstallOutput('a', escape, line));
	NOCTURNE_CHECK(FeedInstallOutput('\n', escape, line));
	NOCTURNE_CHECK(FeedInstallOutput(EOF, escape, line));
	NOCTURNE_CHECK_STRING(line.String(), "a");
}


static void
TestProgressPercent()
{
	float percent = -1;
	NOCTURNE_CHECK(ProgressPercent("Downloading 45%", &percent));
	NOCTURNE_CHECK(percent == 45);
	NOCTURNE_CHECK(ProgressPercent("[100%] done", &percent));
	NOCTURNE_CHECK(percent == 100);
	NOCTURNE_CHECK(ProgressPercent("rate 3.5 kB/s 12%", &percent));
	NOCTURNE_CHECK(percent == 12);

	percent = -1;
	NOCTURNE_CHECK(!ProgressPercent("no number", &percent));
	NOCTURNE_CHECK(!ProgressPercent("% first", &percent));
	NOCTURNE_CHECK(!ProgressPercent("percent: %", &percent));
	NOCTURNE_CHECK(!ProgressPercent("", &percent));
	NOCTURNE_CHECK(percent == -1);
}


static void
TestPictureName()
{
	NOCTURNE_CHECK(IsPictureName("Milky Way.jpg"));
	NOCTURNE_CHECK(IsPictureName("a.png"));
	NOCTURNE_CHECK(!IsPictureName("a.jpeg"));
	NOCTURNE_CHECK(!IsPictureName("a.jpg.txt"));
	NOCTURNE_CHECK(!IsPictureName("notes"));
	// one character shorter than the extension, without the dot
	NOCTURNE_CHECK(!IsPictureName("jpg"));
	NOCTURNE_CHECK(!IsPictureName("png"));
	NOCTURNE_CHECK(!IsPictureName(""));
}


static void
TestDefs()
{
	NOCTURNE_CHECK(kPageCount == 8);
	for (int32 i = 0; i < kPageCount; i++)
		NOCTURNE_CHECK(kPageNames[i] != NULL && kPageWords[i] != NULL);
	NOCTURNE_CHECK_STRING(kPageNames[0], "Appearance");
	NOCTURNE_CHECK_STRING(kSignature, "application/x-vnd.Nocturne-Settings");
	NOCTURNE_CHECK(kDesktops == 4);
}


static void
TestOptionalApps()
{
	std::vector<BString> keys;
	NOCTURNE_CHECK_STRING(OptionalAppsCommand(keys).String(), "");

	keys.push_back("inkwell");
	keys.push_back("claude");
	// the order of the list, not of the choice
	NOCTURNE_CHECK_STRING(
		OptionalAppsCommand(keys).String(), "nocturne_extras claude inkwell 2>&1");

	// only the names of the list reach the shell
	keys.clear();
	keys.push_back("firefox; rm -rf /");
	keys.push_back("nodejs");
	NOCTURNE_CHECK_STRING(OptionalAppsCommand(keys).String(), "");
	keys.push_back("firefox");
	NOCTURNE_CHECK_STRING(OptionalAppsCommand(keys).String(), "nocturne_extras firefox 2>&1");
}


int
main()
{
	TestFeedOutput();
	TestProgressPercent();
	TestPictureName();
	TestDefs();
	TestOptionalApps();
	return NocturneTestResult();
}
