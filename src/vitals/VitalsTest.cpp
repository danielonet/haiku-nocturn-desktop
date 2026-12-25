/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the numbers behind Vitals with known values: `make test`, then ./VitalsTest.


#include <unistd.h>

#include <Directory.h>
#include <Entry.h>
#include <File.h>

#include "History.h"
#include "InstalledApps.h"
#include "ProcessRow.h"
#include "VitalsFormat.h"
#include "VitalsSampling.h"

#include "NocturneFormat.h"
#include "NocturneTest.h"


using namespace Nocturne;


static void
TestFormatBytes()
{
	NOCTURNE_CHECK_STRING(FormatBytes(0).String(), "0 B");
	NOCTURNE_CHECK_STRING(FormatBytes(1023).String(), "1023 B");
	NOCTURNE_CHECK_STRING(FormatBytes(1024).String(), "1.0 KiB");
	NOCTURNE_CHECK_STRING(FormatBytes(1536).String(), "1.5 KiB");
	NOCTURNE_CHECK_STRING(FormatBytes(1024.0 * 1024).String(), "1.0 MiB");
	NOCTURNE_CHECK_STRING(FormatBytes(5.0 * 1024 * 1024 * 1024).String(), "5.0 GiB");
	NOCTURNE_CHECK_STRING(FormatBytes(1024.0 * 1024 * 1024 * 1024).String(), "1.0 TiB");
	// there is no bigger unit
	NOCTURNE_CHECK_STRING(FormatBytes(1024.0 * 1024 * 1024 * 1024 * 1024).String(), "1024.0 TiB");
}


static void
TestFormatPercent()
{
	NOCTURNE_CHECK_STRING(FormatPercent(0).String(), "0 %");
	NOCTURNE_CHECK_STRING(FormatPercent(12.4f).String(), "12 %");
	NOCTURNE_CHECK_STRING(FormatPercent(12.6f).String(), "13 %");
	NOCTURNE_CHECK_STRING(FormatPercent(100).String(), "100 %");
}


static void
TestFormatDuration()
{
	const bigtime_t kMinute = 60000000LL;
	NOCTURNE_CHECK_STRING(FormatDuration(0).String(), "0 min");
	NOCTURNE_CHECK_STRING(FormatDuration(59000000LL).String(), "0 min");
	NOCTURNE_CHECK_STRING(FormatDuration(5 * kMinute).String(), "5 min");
	NOCTURNE_CHECK_STRING(FormatDuration(61 * kMinute).String(), "1 h 1 min");
	NOCTURNE_CHECK_STRING(FormatDuration(24 * 60 * kMinute).String(), "1 d 0 h 0 min");
	NOCTURNE_CHECK_STRING(FormatDuration((25 * 60 + 5) * kMinute).String(), "1 d 1 h 5 min");
	NOCTURNE_CHECK_STRING(FormatDuration((50 * 60 + 30) * kMinute).String(), "2 d 2 h 30 min");
}


static void
TestHistory()
{
	History history;
	NOCTURNE_CHECK(history.Count() == 0);
	NOCTURNE_CHECK(history.Last() == 0);
	NOCTURNE_CHECK(history.Maximum() == 0);

	history.Add(3);
	history.Add(9);
	history.Add(4);
	NOCTURNE_CHECK(history.Count() == 3);
	NOCTURNE_CHECK(history.At(0) == 3);
	NOCTURNE_CHECK(history.Last() == 4);
	NOCTURNE_CHECK(history.Maximum() == 9);

	// it keeps the newest kHistoryLength samples
	History long_;
	for (int32 i = 1; i <= kHistoryLength + 5; i++)
		long_.Add(i);
	NOCTURNE_CHECK(long_.Count() == kHistoryLength);
	NOCTURNE_CHECK(long_.At(0) == 6);
	NOCTURNE_CHECK(long_.Last() == kHistoryLength + 5);

	// a history that only went down has 0 as its largest value
	History negative;
	negative.Add(-4);
	NOCTURNE_CHECK(negative.Maximum() == 0);
}


static ProcessRow
MakeRow(team_id team, const char* name, float cpu, int64 memory, int32 threads)
{
	ProcessRow row;
	row.team = team;
	row.name = name;
	row.cpu = cpu;
	row.memory = memory;
	row.threads = threads;
	row.lastTime = 0;
	row.seen = true;
	return row;
}


static void
TestCompareProcessRows()
{
	ProcessRow alpha = MakeRow(10, "alpha", 5, 100, 2);
	ProcessRow beta = MakeRow(20, "Beta", 50, 50, 8);

	// names ignore the case
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortName, false) < 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortName, true) > 0);
	NOCTURNE_CHECK(CompareProcessRows(beta, alpha, kSortName, false) > 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, alpha, kSortName, false) == 0);

	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortId, false) < 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortId, true) > 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, alpha, kSortId, false) == 0);

	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortCpu, false) < 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortCpu, true) > 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, alpha, kSortCpu, true) == 0);

	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortMemory, false) > 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortMemory, true) < 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, alpha, kSortMemory, false) == 0);

	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortThreads, false) < 0);
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, kSortThreads, true) > 0);

	// a column that does not exist leaves the order alone
	NOCTURNE_CHECK(CompareProcessRows(alpha, beta, 99, false) == 0);
}


static void
TestSampling()
{
	NOCTURNE_CHECK(CpuPercent(500000, 1000000) == 50);
	NOCTURNE_CHECK(CpuPercent(0, 1000000) == 0);
	NOCTURNE_CHECK(CpuPercent(3000000, 1000000) == 100);
	NOCTURNE_CHECK(CpuPercent(-100, 1000000) == 0);

	NOCTURNE_CHECK(UsagePercent(50, 200) == 25);
	NOCTURNE_CHECK(UsagePercent(0, 200) == 0);
	NOCTURNE_CHECK(UsagePercent(5, 0) == 0);

	NOCTURNE_CHECK(ByteRate(2048, 1024, 1000000) == 1024);
	NOCTURNE_CHECK(ByteRate(2048, 1024, 2000000) == 512);
	NOCTURNE_CHECK(ByteRate(1024, 1024, 1000000) == 0);
	// a counter that went back is not a negative rate
	NOCTURNE_CHECK(ByteRate(100, 5000, 1000000) == 0);

	NOCTURNE_CHECK(TeamCpuPercent(300000, 100000, 1000000, false) == 20);
	NOCTURNE_CHECK(TeamCpuPercent(300000, 100000, 1000000, true) == 0);
	NOCTURNE_CHECK(TeamCpuPercent(300000, 0, 1000000, false) == 0);
	NOCTURNE_CHECK(TeamCpuPercent(50000, 100000, 1000000, false) == 0);
}


static void
TestTeamName()
{
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("/bin/bash -c ls", 5).String(), "bash");
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("/boot/system/apps/Terminal", 5).String(),
		"Terminal");
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("tracker --flag", 5).String(), "tracker");
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("", 7).String(), "team 7");
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("/", 8).String(), "team 8");
	NOCTURNE_CHECK_STRING(TeamNameFromArguments("/usr/lib/", 9).String(), "team 9");
}


static void
TestInstalledApps()
{
	BString name;
	BString version;
	NOCTURNE_CHECK(ParsePackageFileName("ale_libs-0.9.2~git-1-x86_64.hpkg", &name, &version));
	NOCTURNE_CHECK_STRING(name.String(), "ale_libs");
	NOCTURNE_CHECK_STRING(version.String(), "0.9.2~git-1");
	NOCTURNE_CHECK(ParsePackageFileName("haiku-r1~beta6_hrev59866-1-x86_64.hpkg", &name,
		&version));
	NOCTURNE_CHECK_STRING(name.String(), "haiku");
	NOCTURNE_CHECK(!ParsePackageFileName("notes.txt", &name, &version));
	NOCTURNE_CHECK(!ParsePackageFileName("x-1.hpkg", &name, &version));

	std::vector<BString> names;
	names.push_back("state_3");
	names.push_back("state_1");
	names.push_back("state_5");
	names.push_back("state_2");
	names.push_back("state_4");
	std::vector<BString> old = OldStates(names, 3);
	NOCTURNE_CHECK(old.size() == 2);
	NOCTURNE_CHECK_STRING(old[0].String(), "state_1");
	NOCTURNE_CHECK_STRING(old[1].String(), "state_2");
	NOCTURNE_CHECK(OldStates(names, 5).empty());
	NOCTURNE_CHECK(OldStates(names, 9).empty());
}


static void
TestRemoveTree()
{
	BString folder("/tmp/vitals-test-");
	folder << static_cast<int32>(getpid());
	BString inner(folder);
	inner << "/a/b";
	create_directory(inner.String(), 0755);
	BString file(inner);
	file << "/data";
	BFile data(file.String(), B_CREATE_FILE | B_WRITE_ONLY);
	data.Write("12345", 5);
	data.Unset();
	// a link out of the tree must not be followed
	BString link(folder);
	link << "/a/out";
	symlink("/tmp", link.String());

	NOCTURNE_CHECK(TreeSize(folder.String()) >= 5);
	NOCTURNE_CHECK(RemoveTree(folder.String()) == B_OK);
	BEntry gone(folder.String());
	NOCTURNE_CHECK(!gone.Exists());
	BEntry tmp("/tmp");
	NOCTURNE_CHECK(tmp.Exists());
}


int
main()
{
	TestFormatBytes();
	TestFormatPercent();
	TestFormatDuration();
	TestHistory();
	TestCompareProcessRows();
	TestSampling();
	TestTeamName();
	TestInstalledApps();
	TestRemoveTree();
	return NocturneTestResult();
}
