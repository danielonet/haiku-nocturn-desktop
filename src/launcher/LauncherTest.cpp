/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the text logic of Nocturne Launcher (query predicates, escaping, hidden paths, built-in
// actions) without a window or a query: `make test`, then ./LauncherTest.


#include "HandbookDocument.h"
#include "HandbookIndex.h"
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
	NOCTURNE_CHECK(kGroupCount == 6);
	NOCTURNE_CHECK_STRING(kGroupTitles[kApps], "APPS");
	NOCTURNE_CHECK_STRING(kGroupTitles[kHandbook], "HANDBOOK");
	NOCTURNE_CHECK_STRING(kGroupKeys[kHandbook], "handbook");
	NOCTURNE_CHECK_STRING(kGroupKeys[kActionGroup], "actions");
	NOCTURNE_CHECK_STRING(kSignature, "application/x-vnd.Nocturne-Launcher");
}


static const char* const kPage =
	"<?xml version=\"1.0\"?><html><head><title>Shortcuts &amp; keys</title>"
	"<style>p { color: red }</style></head><body>"
	"<div id=\"banner\"><span>User guide</span></div>"
	"<div class=\"nav\"><ul><li>English</li><li>Deutsch</li></ul></div>"
	"<div id=\"content\">\n<h1>Shortcuts</h1>\n"
	"<p>Press <b>Alt</b> and   <tt>Tab</tt> to switch\nwindows. See "
	"<a href=\"deskbar.html\">the Deskbar</a> &mdash; or &lt;nothing&gt;.</p>"
	"<ul><li>First</li><li>Second &#8212; item</li></ul>"
	"<pre>ls -l\n  cd /</pre><!-- <p>hidden</p> -->"
	"<h3>Small</h3><p>End &unknown; &amp;</p></div>"
	"<div class=\"nav\"><a href=\"next.html\">Next</a></div></body></html>";


static void
TestHandbookDocument()
{
	HandbookDocument document;
	document.SetTo(kPage);
	NOCTURNE_CHECK_STRING(document.Title().String(), "Shortcuts & keys");
	// the banner, the language menu, the comment, the style and the links below are left out
	NOCTURNE_CHECK(document.CountBlocks() == 7);
	if (document.CountBlocks() != 7)
		return;
	NOCTURNE_CHECK(document.BlockAt(0).kind == kHandbookHeading1);
	NOCTURNE_CHECK_STRING(document.BlockAt(0).Text().String(), "Shortcuts");
	NOCTURNE_CHECK(document.BlockAt(1).kind == kHandbookParagraph);
	NOCTURNE_CHECK_STRING(document.BlockAt(1).Text().String(),
		"Press Alt and Tab to switch windows. See the Deskbar \xe2\x80\x94 or <nothing>.");
	// styles: bold, code and a link with its address
	const HandbookBlock& paragraph = document.BlockAt(1);
	bool bold = false;
	bool code = false;
	BString target;
	for (size_t i = 0; i < paragraph.runs.size(); i++) {
		if ((paragraph.runs[i].style & kRunBold) != 0 && paragraph.runs[i].text == "Alt")
			bold = true;
		if ((paragraph.runs[i].style & kRunCode) != 0 && paragraph.runs[i].text == "Tab")
			code = true;
		if ((paragraph.runs[i].style & kRunLink) != 0)
			target = paragraph.runs[i].target;
	}
	NOCTURNE_CHECK(bold);
	NOCTURNE_CHECK(code);
	NOCTURNE_CHECK_STRING(target.String(), "deskbar.html");
	NOCTURNE_CHECK(document.BlockAt(2).kind == kHandbookListItem);
	NOCTURNE_CHECK_STRING(document.BlockAt(3).Text().String(), "Second \xe2\x80\x94 item");
	// code keeps its lines and its spaces
	NOCTURNE_CHECK(document.BlockAt(4).kind == kHandbookCode);
	NOCTURNE_CHECK_STRING(document.BlockAt(4).Text().String(), "ls -l\n  cd /");
	NOCTURNE_CHECK(document.BlockAt(5).kind == kHandbookHeading3);
	// an entity that is not known stays as it was written
	NOCTURNE_CHECK_STRING(document.BlockAt(6).Text().String(), "End &unknown; &");

	NOCTURNE_CHECK_STRING(DecodeHtmlEntity("amp").String(), "&");
	NOCTURNE_CHECK_STRING(DecodeHtmlEntity("#65").String(), "A");
	NOCTURNE_CHECK_STRING(DecodeHtmlEntity("#x41").String(), "A");
	NOCTURNE_CHECK_STRING(DecodeHtmlEntity("nothing").String(), "");

	// a page without the marks of the User Guide is read from its body
	HandbookDocument plain;
	plain.SetTo("<html><body><p>Just <i>text</i></p></body></html>");
	NOCTURNE_CHECK(plain.CountBlocks() == 1);
	NOCTURNE_CHECK_STRING(plain.PlainText().String(), "Just text");
	// and a page with nothing in it has nothing
	plain.SetTo("");
	NOCTURNE_CHECK(plain.CountBlocks() == 0);
}


static void
TestHandbookSearch()
{
	BString title("Workspaces");
	BString text("Haiku has many workspaces. Switch between them with the keyboard.");
	NOCTURNE_CHECK(HandbookMatches(title, text, "workspaces"));
	NOCTURNE_CHECK(HandbookMatches(title, text, "KEYBOARD switch"));
	NOCTURNE_CHECK(!HandbookMatches(title, text, "keyboard mouse"));
	NOCTURNE_CHECK(!HandbookMatches(title, text, ""));
	NOCTURNE_CHECK(!HandbookMatches(title, text, "   "));
	// a word in the title counts more than one in the text
	NOCTURNE_CHECK(HandbookScore(title, text, "workspaces")
		> HandbookScore(BString("Other"), text, "workspaces"));

	BString snippet = HandbookSnippet(text, "keyboard", 30);
	NOCTURNE_CHECK(snippet.IFindFirst("keyboard") >= 0);
	NOCTURNE_CHECK(snippet.StartsWith("..."));
	NOCTURNE_CHECK(snippet.Length() < 45);
	// short text is whole, with nothing cut off
	NOCTURNE_CHECK_STRING(HandbookSnippet(BString("Short text"), "text", 120).String(),
		"Short text");

	NOCTURNE_CHECK_STRING(HandbookBody(BString("Workspaces"),
		BString("Workspaces Workspaces are virtual")).String(), "Workspaces are virtual");
	NOCTURNE_CHECK_STRING(HandbookBody(BString("Other"), BString("Workspaces are")).String(),
		"Workspaces are");

	std::vector<BString> languages;
	languages.push_back("xx-YY");
	NOCTURNE_CHECK_STRING(HandbookFolderFor("/this/folder/does/not/exist", languages).String(),
		"en");
}


int
main()
{
	TestHandbookDocument();
	TestHandbookSearch();
	TestEscapeQuery();
	TestGroupPredicate();
	TestHiddenPaths();
	TestPeopleSubtitle();
	TestActions();
	TestGroups();
	return NocturneTestResult();
}
