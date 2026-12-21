/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the text logic of Nocturne Launcher (query predicates, escaping, hidden paths, built-in
// actions) without a window or a query: `make test`, then ./LauncherTest.


#include "LauncherActions.h"
#include "LauncherDefs.h"
#include "LauncherSearch.h"

#include "NocturneTest.h"


static void
TestEscapeQuery()
{
	NOCTURNE_CHECK_STRING(EscapeQuery("plain").String(), "plain");
	NOCTURNE_CHECK_STRING(EscapeQuery("").String(), "");
	NOCTURNE_CHECK_STRING(EscapeQuery("say \"hi\"").String(), "say \\\"hi\\\"");
	NOCTURNE_CHECK_STRING(EscapeQuery("a\\b").String(), "a\\\\b");
	NOCTURNE_CHECK_STRING(EscapeQuery("\"\\").String(), "\\\"\\\\");
	// wildcards and brackets are the user's to type
	NOCTURNE_CHECK_STRING(EscapeQuery("a*(b)").String(), "a*(b)");
}


static void
TestGroupPredicate()
{
	NOCTURNE_CHECK_STRING(GroupPredicate(kApps, "ed").String(),
		"(name==\"*ed*\")&&(BEOS:TYPE==\"application/x-vnd.Be-elfexecutable\")");
	NOCTURNE_CHECK_STRING(GroupPredicate(kMail, "ed").String(),
		"((MAIL:subject==\"*ed*\")||(MAIL:from==\"*ed*\"))");
	NOCTURNE_CHECK_STRING(GroupPredicate(kPeople, "ed").String(),
		"((META:name==\"*ed*\")||(META:email==\"*ed*\"))");
	NOCTURNE_CHECK_STRING(GroupPredicate(kFiles, "ed").String(),
		"(name==\"*ed*\")&&(BEOS:TYPE!=\"application/x-vnd.Be-elfexecutable\")"
		"&&(BEOS:TYPE!=\"text/x-email\")");
	NOCTURNE_CHECK_STRING(GroupPredicate(kActionGroup, "ed").String(), "");
}


static void
TestHiddenPaths()
{
	NOCTURNE_CHECK(IsHiddenResultPath("/boot/home/Desktop/Trash/file"));
	NOCTURNE_CHECK(IsHiddenResultPath("/boot/system/packages/x.hpkg/bin/x"));
	NOCTURNE_CHECK(!IsHiddenResultPath("/boot/system/apps/Terminal"));
	NOCTURNE_CHECK(!IsHiddenResultPath("/boot/home/Trashcan"));
	NOCTURNE_CHECK(!IsHiddenResultPath("/boot/system/packagesx"));
	NOCTURNE_CHECK(!IsHiddenResultPath(""));
}


static void
TestPeopleSubtitle()
{
	NOCTURNE_CHECK_STRING(PeopleSubtitle("").String(), "People file");
	NOCTURNE_CHECK_STRING(PeopleSubtitle("a@b.c").String(), "People file \xC2\xB7 a@b.c");
}


static void
TestActions()
{
	NOCTURNE_CHECK(kActionCount == 7);
	for (int32 i = 0; i < kActionCount; i++) {
		NOCTURNE_CHECK(kActions[i].title != NULL && kActions[i].subtitle != NULL);
		// an action opens an application or a path, and never both
		NOCTURNE_CHECK((kActions[i].signature != NULL) != (kActions[i].path != NULL));
	}

	NOCTURNE_CHECK(ActionMatches(kActions[0], "settings"));
	NOCTURNE_CHECK(ActionMatches(kActions[0], "PALETTE"));
	NOCTURNE_CHECK(ActionMatches(kActions[3], "command"));
	NOCTURNE_CHECK(!ActionMatches(kActions[3], "palette"));
	NOCTURNE_CHECK(ActionMatches(kActions[5], "restart"));
	NOCTURNE_CHECK(ActionMatches(kActions[6], "computer off"));
}


static void
TestGroups()
{
	NOCTURNE_CHECK(kGroupCount == 5);
	NOCTURNE_CHECK_STRING(kGroupTitles[kApps], "APPS");
	NOCTURNE_CHECK_STRING(kGroupKeys[kActionGroup], "actions");
	NOCTURNE_CHECK_STRING(kSignature, "application/x-vnd.Nocturne-Launcher");
}


int
main()
{
	TestEscapeQuery();
	TestGroupPredicate();
	TestHiddenPaths();
	TestPeopleSubtitle();
	TestActions();
	TestGroups();
	return NocturneTestResult();
}
