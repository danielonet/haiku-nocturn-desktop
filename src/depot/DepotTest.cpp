/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the parts of Depot that need no window: reading the server's list, finding packages and
// reading the archive of icons. `make test`, then ./DepotTest.


#include <stdio.h>
#include <string.h>

#include <set>
#include <vector>

#include "IconArchive.h"
#include "InstallProgress.h"
#include "NocturneTest.h"
#include "PackageCatalog.h"
#include "PackageFilter.h"


static const char* const kJson =
	"{\"info\": {}, \"items\": ["
	"{\"name\": \"koder\", \"prominenceOrdering\": 100, \"isDesktop\": true,"
	" \"isNativeDesktop\": true, \"derivedRating\": 4.5, \"derivedRatingSampleSize\": 12,"
	" \"pkgCategories\": [{\"code\": \"development\"}],"
	" \"pkgVersions\": [{\"architectureCode\": \"x86_64\", \"major\": \"1\", \"minor\": \"2\","
	" \"revision\": 3, \"payloadLength\": 2048, \"modifyTimestamp\": 1700000000000,"
	" \"title\": \"Koder\","
	" \"summary\": \"Code editor\", \"description\": \"An editor.\"}]},"
	"{\"name\": \"vision\", \"prominenceOrdering\": 1000, \"isDesktop\": true,"
	" \"isNativeDesktop\": false, \"pkgCategories\": [{\"code\": \"internetandnetwork\"}],"
	" \"pkgVersions\": [{\"architectureCode\": \"source\", \"major\": \"9\", \"title\": \"X\"},"
	" {\"architectureCode\": \"x86_64\", \"major\": \"0\", \"minor\": \"9\", \"micro\": \"4\","
	" \"revision\": 1, \"title\": \"Vision\", \"summary\": \"IRC client\"}]},"
	"{\"name\": \"libfoo\", \"prominenceOrdering\": 1000, \"isDesktop\": false,"
	" \"pkgVersions\": [{\"architectureCode\": \"x86_64\", \"major\": \"2\","
	" \"title\": \"Libfoo\", \"summary\": \"A library for editors\"}]},"
	"{\"name\": \"sourceonly\", \"pkgVersions\": [{\"architectureCode\": \"source\","
	" \"major\": \"1\", \"title\": \"Source only\"}]},"
	"{\"name\": \"caf\\u00e9\", \"prominenceOrdering\": 300, \"isDesktop\": true,"
	" \"pkgVersions\": [{\"architectureCode\": \"any\", \"major\": \"1\","
	" \"title\": \"Caf\\u00e9 Editor\", \"summary\": \"Edits menus\"}]},"
	"{\"name\": \"koder_devel\", \"pkgVersions\": [{\"architectureCode\": \"x86_64\","
	" \"major\": \"1\", \"title\": \"Koder development files\"}]},"
	"{\"name\": \"koder_debuginfo\", \"pkgVersions\": [{\"architectureCode\": \"x86_64\","
	" \"major\": \"1\", \"title\": \"Koder debug info\"}]}"
	"]}";


static void
TestCatalog()
{
	PackageCatalog catalog;
	NOCTURNE_CHECK(catalog.ParseJson(BString(kJson)) == B_OK);
	// the package that only has source is left out
	NOCTURNE_CHECK(catalog.CountPackages() == 6);

	const DepotPackage& koder = catalog.PackageAt(0);
	NOCTURNE_CHECK_STRING(koder.name.String(), "koder");
	NOCTURNE_CHECK_STRING(koder.title.String(), "Koder");
	NOCTURNE_CHECK_STRING(koder.summary.String(), "Code editor");
	NOCTURNE_CHECK_STRING(koder.version.String(), "1.2-3");
	NOCTURNE_CHECK_STRING(koder.category.String(), "development");
	NOCTURNE_CHECK(koder.size == 2048);
	NOCTURNE_CHECK(koder.prominence == 100);
	NOCTURNE_CHECK(koder.nativeDesktop);
	NOCTURNE_CHECK(koder.rating > 4.4f && koder.rating < 4.6f);
	NOCTURNE_CHECK(koder.ratingCount == 12);
	NOCTURNE_CHECK(koder.modified == 1700000000);
	NOCTURNE_CHECK(koder.kind == kKindApplication);

	// the version that is not source is taken
	const DepotPackage& vision = catalog.PackageAt(1);
	NOCTURNE_CHECK_STRING(vision.title.String(), "Vision");
	NOCTURNE_CHECK_STRING(vision.version.String(), "0.9.4-1");
	NOCTURNE_CHECK(vision.rating == 0);
	NOCTURNE_CHECK(catalog.PackageAt(2).kind == kKindLibrary);
	NOCTURNE_CHECK(catalog.PackageAt(4).kind == kKindDevelopment);
	NOCTURNE_CHECK(catalog.PackageAt(5).kind == kKindDebug);

	// a title that is missing is the name
	NOCTURNE_CHECK(catalog.ParseJson(BString("{\"items\": [{\"name\": \"x\","
		" \"pkgVersions\": [{\"major\": \"1\"}]}]}")) == B_OK);
	NOCTURNE_CHECK_STRING(catalog.PackageAt(0).title.String(), "x");

	NOCTURNE_CHECK(catalog.ParseJson(BString("not json")) != B_OK);
	NOCTURNE_CHECK(catalog.ParseJson(BString("{\"other\": 1}")) == B_BAD_DATA);
	// a list that is cut off is not taken half
	NOCTURNE_CHECK(catalog.ParseJson(BString("{\"items\": [{\"name\": \"a\"")) != B_OK);
	NOCTURNE_CHECK(catalog.CountPackages() == 0);
}


static void
TestFilter()
{
	PackageCatalog catalog;
	catalog.ParseJson(BString(kJson));
	const std::vector<DepotPackage>& packages = catalog.Packages();
	std::set<BString> installed;
	installed.insert("vision");
	std::vector<int32> found;
	PackageQuery query;

	// Featured: the prominent ones, the most prominent first
	query.section = kSectionFeatured;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 2);
	NOCTURNE_CHECK(found[0] == 0);
	NOCTURNE_CHECK(found[1] == 3);

	// All packages: the applications by title, accents ignored, without the library
	query.section = kSectionAll;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 3);
	NOCTURNE_CHECK(found[0] == 3);
	NOCTURNE_CHECK(found[1] == 0);
	NOCTURNE_CHECK(found[2] == 1);

	query.category = "development";
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 0);
	query.category = "";

	query.section = kSectionInstalled;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 1);

	// the Show menu: development files and debug information are hidden until asked for
	query.section = kSectionAll;
	query.kinds = 1 << kKindDevelopment;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 4);
	query.kinds = 1 << kKindDebug;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 5);
	query.kinds = 1 << kKindLibrary;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 2);
	// only the applications written for Haiku
	query.kinds = 1 << kKindApplication;
	query.nativeOnly = true;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 0);
	query.nativeOnly = false;

	// a search follows the Show menu: the library is not looked at until its kind is shown
	query.text = "edit";
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 2);
	query.kinds = kAllKinds;

	// a search looks at the packages, the best match first: the title starts with it, then the
	// title has it, then the name, then the summary
	query.section = kSectionAll;
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 3);
	NOCTURNE_CHECK(found[0] == 3);
	NOCTURNE_CHECK(found[2] == 2);

	// every word has to be there; accents and capitals do not matter
	query.text = "CAFE  editor";
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.size() == 1 && found[0] == 3);
	query.text = "irc nothing";
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.empty());

	// a search inside Installed only finds what is installed
	query.section = kSectionInstalled;
	query.text = "edit";
	FindPackages(packages, query, installed, found);
	NOCTURNE_CHECK(found.empty());
}


static void
TestKinds()
{
	NOCTURNE_CHECK(KindOf("koder", true, true) == kKindApplication);
	NOCTURNE_CHECK(KindOf("haikuporter", false, true) == kKindApplication);
	NOCTURNE_CHECK(KindOf("libpng16", false, false) == kKindLibrary);
	NOCTURNE_CHECK(KindOf("libpng16_devel", false, false) == kKindDevelopment);
	NOCTURNE_CHECK(KindOf("haiku_userguide_doc", false, false) == kKindDevelopment);
	NOCTURNE_CHECK(KindOf("koder_debuginfo", true, true) == kKindDebug);
	NOCTURNE_CHECK(KindOf("koder_source", true, true) == kKindDebug);
	// _devel has to end the name
	NOCTURNE_CHECK(KindOf("develop", false, false) == kKindLibrary);
	NOCTURNE_CHECK_STRING(KindTitle(kKindApplication), "Application");
	NOCTURNE_CHECK_STRING(KindTitle(kKindDebug), "Debug information");
	NOCTURNE_CHECK_STRING(KindTitle(99), "");
}


static void
TestCategories()
{
	NOCTURNE_CHECK(CountCategories() == 12);
	NOCTURNE_CHECK_STRING(CategoryCode(0), "audio");
	NOCTURNE_CHECK_STRING(CategoryCode(99), "");
	NOCTURNE_CHECK_STRING(CategoryTitle("games"), "Games");
	NOCTURNE_CHECK_STRING(CategoryTitle("systemandutilities"), "System and utilities");
	NOCTURNE_CHECK_STRING(CategoryTitle("nothing"), "");
}


// BString::Append stops at a zero byte, which a tar is full of.
static void
AppendBytes(BString& text, const char* bytes, size_t count)
{
	int32 length = text.Length();
	char* buffer = text.LockBuffer(length + count);
	memcpy(buffer + length, bytes, count);
	text.UnlockBuffer(length + count);
}


// One entry of a tar: a 512 byte header and the data padded to a whole block.
static void
AddTarEntry(BString& tar, const char* name, char kind, const char* contents)
{
	char header[512];
	memset(header, 0, sizeof(header));
	strncpy(header, name, 100);
	// the test entries are short; the limit tells the compiler the number fits the field
	unsigned long size = strlen(contents) % 100000;
	snprintf(header + 124, 13, "%011lo", size);
	header[156] = kind;
	AppendBytes(tar, header, sizeof(header));
	AppendBytes(tar, contents, strlen(contents));
	size_t padding = (512 - strlen(contents) % 512) % 512;
	char zeros[512];
	memset(zeros, 0, sizeof(zeros));
	AppendBytes(tar, zeros, padding);
}


static void
TestIconArchive()
{
	BString tar;
	AddTarEntry(tar, "hicn/", '5', "");
	AddTarEntry(tar, "hicn/koder/icon.hvif", '0', "not really an icon");
	AddTarEntry(tar, "hicn/koder/32.png", '0', "png");
	AddTarEntry(tar, "hicn/vision/icon.hvif", '0', "x");
	AddTarEntry(tar, "hicn/info.json", '0', "{}");
	char end[1024];
	memset(end, 0, sizeof(end));
	AppendBytes(tar, end, sizeof(end));

	IconArchive archive;
	NOCTURNE_CHECK(archive.SetTo(tar) == B_OK);
	NOCTURNE_CHECK(archive.HasIcon("koder"));
	NOCTURNE_CHECK(archive.HasIcon("vision"));
	// only the vector icons are indexed
	NOCTURNE_CHECK(!archive.HasIcon("info.json"));
	NOCTURNE_CHECK(!archive.HasIcon("missing"));
	NOCTURNE_CHECK(archive.CreateIcon("missing", 32) == NULL);

	// a tar cut short does not crash the walk
	BString cut;
	AppendBytes(cut, tar.String(), 700);
	NOCTURNE_CHECK(archive.SetTo(cut) == B_OK);
	NOCTURNE_CHECK(!archive.HasIcon("vision"));
}


// The output pkgman printed when `tree` was installed on Haiku, line by line.
static void
TestInstallProgress()
{
	InstallProgress progress;
	progress.Start("tree", false);
	NOCTURNE_CHECK(progress.Phase() == kPhaseStarting);
	NOCTURNE_CHECK(progress.Fraction() == 0);

	progress.Feed("100% repochecksum-1 [65 bytes]");
	NOCTURNE_CHECK(progress.Phase() == kPhaseStarting);
	progress.Feed("Validating checksum for HaikuPorts...done.");
	NOCTURNE_CHECK(progress.Phase() == kPhaseChecking);
	progress.Feed("The following changes will be made:");
	NOCTURNE_CHECK(progress.Phase() == kPhasePlan);
	progress.Feed("  in system:");
	progress.Feed("    install package tree-2.2.1-1 from repository HaikuPorts");
	NOCTURNE_CHECK(progress.Changes().size() == 1);
	NOCTURNE_CHECK_STRING(progress.Changes()[0].String(),
		"install package tree-2.2.1-1 from repository HaikuPorts");

	// the percentage of a download is redrawn: one line of the log for it
	size_t before = progress.Lines().size();
	progress.Feed("  40% tree-2.2.1-1-x86_64.hpkg [44.71 KiB]");
	NOCTURNE_CHECK(progress.Phase() == kPhaseDownloading);
	NOCTURNE_CHECK_STRING(progress.PhaseText().String(),
		"Downloading tree-2.2.1-1-x86_64.hpkg 40%");
	float middle = progress.Fraction();
	progress.Feed("  100% tree-2.2.1-1-x86_64.hpkg [44.71 KiB]");
	NOCTURNE_CHECK(progress.Lines().size() == before + 1);
	NOCTURNE_CHECK(progress.Fraction() > middle);

	// with several packages to download the bar goes on from one to the next
	InstallProgress several;
	several.Start("app", false);
	several.Feed("The following changes will be made:");
	several.Feed("    install package lib-1-1 from repository R");
	several.Feed("    install package app-1-1 from repository R");
	several.Feed("  100% lib-1-1-x86_64.hpkg [1 KiB]");
	float afterFirst = several.Fraction();
	several.Feed("  50% app-1-1-x86_64.hpkg [1 KiB]");
	NOCTURNE_CHECK(several.Fraction() > afterFirst);
	several.Feed("  100% app-1-1-x86_64.hpkg [1 KiB]");
	NOCTURNE_CHECK(several.Fraction() < 0.81f && several.Fraction() > 0.79f);

	progress.Feed("[system] Applying changes ...");
	NOCTURNE_CHECK(progress.Phase() == kPhaseApplying);
	NOCTURNE_CHECK(progress.Fraction() > 0.8f && progress.Fraction() < 1);
	progress.Feed("[system] Cleaning up ...");
	NOCTURNE_CHECK(progress.Phase() == kPhaseCleaning);
	progress.Feed("   ");
	progress.Finish(true);
	NOCTURNE_CHECK(progress.Phase() == kPhaseDone);
	NOCTURNE_CHECK(progress.Fraction() == 1);
	NOCTURNE_CHECK_STRING(progress.PhaseText().String(), "Installed");
	NOCTURNE_CHECK(!progress.Failed());

	// a failure stays at the step it stopped at
	progress.Start("nope", true);
	progress.Feed("Validating checksum for HaikuPorts...done.");
	progress.Finish(false);
	NOCTURNE_CHECK(progress.Failed());
	NOCTURNE_CHECK(progress.Phase() == kPhaseChecking);
	NOCTURNE_CHECK_STRING(progress.PhaseText().String(), "Failed: Checking the package lists");
	NOCTURNE_CHECK(progress.Lines().size() == 1);
}


int
main()
{
	TestCatalog();
	TestFilter();
	TestKinds();
	TestCategories();
	TestIconArchive();
	TestInstallProgress();
	return NocturneTestResult();
}
