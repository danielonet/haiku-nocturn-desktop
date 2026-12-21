/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the parts of Updates that need no window: the labels, the order of the cards and the
// reading of pkgman's output. `make test`, then ./UpdatesTest.


#include <algorithm>
#include <vector>

#include "CardOrder.h"
#include "NocturneTest.h"
#include "UpdatesLabels.h"


using namespace Nocturne;


static void
TestLabels()
{
	NOCTURNE_CHECK_STRING(TabName(kUpdateApplication), "Applications");
	NOCTURNE_CHECK_STRING(TabName(kUpdateSystem), "System");
	NOCTURNE_CHECK_STRING(TabName(kUpdateTool), "Tools");
	NOCTURNE_CHECK_STRING(TabName(kUpdateLibrary), "Libraries & Dev");
	NOCTURNE_CHECK_STRING(TabName(kUpdateOther), "Other");
	NOCTURNE_CHECK_STRING(TabName(99), "Other");

	NOCTURNE_CHECK_STRING(BadgeName(kUpdateApplication), "App");
	NOCTURNE_CHECK_STRING(BadgeName(kUpdateSystem), "System");
	NOCTURNE_CHECK_STRING(BadgeName(kUpdateTool), "Tools");
	NOCTURNE_CHECK_STRING(BadgeName(kUpdateLibrary), "Library");
	// a package of no known kind gets no label
	NOCTURNE_CHECK_STRING(BadgeName(kUpdateOther), "");
}


static Card*
MakeCard(const char* name, int32 kind, bool needsRestart)
{
	Card* card = new Card;
	card->item.name = name;
	card->item.kind = kind;
	card->item.needsRestart = needsRestart;
	card->icon = NULL;
	card->state = kCardIdle;
	card->selected = false;
	return card;
}


static std::string
OrderedNames(const std::vector<Card*>& cards, int32 sort)
{
	std::vector<int32> order;
	for (size_t i = 0; i < cards.size(); i++)
		order.push_back(static_cast<int32>(i));
	std::sort(order.begin(), order.end(), CardOrder(cards, sort));
	std::string names;
	for (size_t i = 0; i < order.size(); i++) {
		if (i > 0)
			names += " ";
		names += cards[order[i]]->item.name.String();
	}
	return names;
}


static void
TestCardOrder()
{
	std::vector<Card*> cards;
	cards.push_back(MakeCard("zlib", kUpdateLibrary, false));
	cards.push_back(MakeCard("webpositive", kUpdateApplication, false));
	cards.push_back(MakeCard("haiku", kUpdateSystem, true));
	cards.push_back(MakeCard("mc", kUpdateTool, false));
	cards.push_back(MakeCard("aaa", kUpdateOther, false));
	cards.push_back(MakeCard("terminal", kUpdateApplication, false));
	cards.push_back(MakeCard("cairo", kUpdateLibrary, true));

	// the ones that ask for a restart first, then system, apps, tools, libraries and the rest
	NOCTURNE_CHECK_STRING(OrderedNames(cards, kSortPriority),
		"haiku cairo terminal webpositive mc zlib aaa");
	// by name only
	NOCTURNE_CHECK_STRING(OrderedNames(cards, kSortName),
		"aaa cairo haiku mc terminal webpositive zlib");
	// by kind, then by name, whether a restart is needed or not
	NOCTURNE_CHECK_STRING(OrderedNames(cards, kSortKind),
		"haiku terminal webpositive mc cairo zlib aaa");

	for (size_t i = 0; i < cards.size(); i++)
		delete cards[i];
}


static void
TestParseUpdateOutput()
{
	std::vector<UpdateItem> items;
	const char* output =
		"Refreshing repository: HaikuPorts\n"
		"Checking dependencies...\n"
		"upgrade package gcc-15.3.0_2026_10_11-1 to 15.4.0-2 from repository HaikuPorts\n"
		"upgrade package haiku-r1~beta5_hrev59800-1 to r1~beta5_hrev59850-1 from repository"
		" haiku\n"
		"upgrade package haiku_loader-r1~beta5-1 to r1~beta5-2 from repository haiku\n"
		"Do you want to continue [yes/no]? no\n";
	NOCTURNE_CHECK(ParseUpdateOutput(output, items) == 3);
	NOCTURNE_CHECK(items.size() == 3);

	NOCTURNE_CHECK_STRING(items[0].name.String(), "gcc");
	NOCTURNE_CHECK_STRING(items[0].oldVersion.String(), "15.3.0_2026_10_11-1");
	NOCTURNE_CHECK_STRING(items[0].newVersion.String(), "15.4.0-2");
	NOCTURNE_CHECK_STRING(items[0].repository.String(), "HaikuPorts");
	NOCTURNE_CHECK(items[0].kind == kUpdateOther);
	NOCTURNE_CHECK(!items[0].needsRestart);

	// the system and the boot loader ask for a restart
	NOCTURNE_CHECK_STRING(items[1].name.String(), "haiku");
	NOCTURNE_CHECK(items[1].needsRestart);
	NOCTURNE_CHECK(items[1].kind == kUpdateSystem);
	NOCTURNE_CHECK_STRING(items[1].newVersion.String(), "r1~beta5_hrev59850-1");
	NOCTURNE_CHECK_STRING(items[2].name.String(), "haiku_loader");
	NOCTURNE_CHECK(items[2].needsRestart);

	// lines that are not complete are left out
	items.clear();
	const char* broken =
		"upgrade package nodash to 2 from repository x\n"
		"upgrade package a-1 from repository x to 2\n"
		"upgrade package a-1 to 2\n"
		"upgrade package\n"
		"something else\n"
		"upgrade package b-1 to 2 from repository  spaced  \n";
	NOCTURNE_CHECK(ParseUpdateOutput(broken, items) == 1);
	NOCTURNE_CHECK_STRING(items[0].name.String(), "b");
	NOCTURNE_CHECK_STRING(items[0].repository.String(), "spaced");

	items.clear();
	NOCTURNE_CHECK(ParseUpdateOutput("", items) == 0);
	NOCTURNE_CHECK(ParseUpdateOutput("nothing to do\n", items) == 0);
	NOCTURNE_CHECK(items.empty());
}


static void
TestParseDownloadedPackage()
{
	BString name;
	NOCTURNE_CHECK(ParseDownloadedPackage(
		"  100% gcc-15.3.0_2026_10_11-2-x86_64.hpkg [128.4 MiB]", name));
	NOCTURNE_CHECK_STRING(name.String(), "gcc");
	NOCTURNE_CHECK(ParseDownloadedPackage("100% haiku-r1~beta5-1-x86_64.hpkg", name));
	NOCTURNE_CHECK_STRING(name.String(), "haiku");

	// a download that is not finished, and other lines
	NOCTURNE_CHECK(!ParseDownloadedPackage("  45% gcc-15.3.0-2-x86_64.hpkg [60 MiB]", name));
	NOCTURNE_CHECK(!ParseDownloadedPackage("100% done", name));
	NOCTURNE_CHECK(!ParseDownloadedPackage("100% -1.hpkg", name));
	NOCTURNE_CHECK(!ParseDownloadedPackage("", name));
}


int
main()
{
	TestLabels();
	TestCardOrder();
	TestParseUpdateOutput();
	TestParseDownloadedPackage();
	return NocturneTestResult();
}
