/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HandbookIndex.h"

#include <ctype.h>
#include <string.h>
#include <strings.h>

#include <algorithm>

#include <AutoLocker.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <LocaleRoster.h>
#include <Locker.h>
#include <Message.h>
#include <Path.h>

#include "HandbookDocument.h"


const char* const kHandbookFolder = "/boot/system/documentation/userguide";


static void
SplitWords(const char* words, std::vector<BString>& list)
{
	BString current;
	for (const char* c = words; ; c++) {
		if (*c == '\0' || isspace(static_cast<unsigned char>(*c))) {
			if (current.Length() > 0)
				list.push_back(current);
			current = "";
			if (*c == '\0')
				break;
		} else
			current << *c;
	}
}


bool
HandbookMatches(const BString& title, const BString& text, const char* words)
{
	std::vector<BString> list;
	SplitWords(words, list);
	if (list.empty())
		return false;
	for (size_t i = 0; i < list.size(); i++) {
		if (title.IFindFirst(list[i].String()) < 0 && text.IFindFirst(list[i].String()) < 0)
			return false;
	}
	return true;
}


int32
HandbookScore(const BString& title, const BString& text, const char* words)
{
	std::vector<BString> list;
	SplitWords(words, list);
	int32 score = 0;
	for (size_t i = 0; i < list.size(); i++) {
		if (title.IFindFirst(list[i].String()) >= 0)
			score += 100;
		// each time the word is in the text, up to ten times
		int32 at = 0;
		for (int32 count = 0; count < 10; count++) {
			at = text.IFindFirst(list[i].String(), at);
			if (at < 0)
				break;
			score++;
			at += list[i].Length();
		}
	}
	return score;
}


BString
HandbookBody(const BString& title, const BString& text)
{
	BString body(text);
	if (title.Length() > 0 && body.ICompare(title.String(), title.Length()) == 0) {
		body.Remove(0, title.Length());
		body.Trim();
	}
	return body;
}


BString
HandbookSnippet(const BString& text, const char* words, int32 width)
{
	std::vector<BString> list;
	SplitWords(words, list);
	int32 first = -1;
	int32 length = 0;
	for (size_t i = 0; i < list.size(); i++) {
		int32 at = text.IFindFirst(list[i].String());
		if (at >= 0 && (first < 0 || at < first)) {
			first = at;
			length = list[i].Length();
		}
	}
	if (first < 0)
		first = 0;

	int32 start = std::max(static_cast<int32>(0), first - width / 3);
	int32 end = std::min(text.Length(), start + width);
	// not in the middle of a word, or of a UTF-8 character
	while (start > 0 && start < first && !isspace(static_cast<unsigned char>(text[start - 1])))
		start++;
	while (end < text.Length() && end > first + length
		&& !isspace(static_cast<unsigned char>(text[end])))
		end--;

	BString snippet;
	text.CopyInto(snippet, start, end - start);
	snippet.Trim();
	BString result;
	if (start > 0)
		result << "...";
	result << snippet;
	if (end < text.Length())
		result << "...";
	return result;
}


BString
HandbookFolderFor(const char* guideFolder, const std::vector<BString>& languages)
{
	for (size_t i = 0; i < languages.size(); i++) {
		// "pt-BR" is the folder "pt_BR"; the language alone is the next best
		BString full = languages[i];
		full.ReplaceAll('-', '_');
		BString plain = full;
		int32 underscore = plain.FindFirst('_');
		if (underscore > 0)
			plain.Truncate(underscore);
		BString candidates[2] = {full, plain};
		for (int32 j = 0; j < 2; j++) {
			BString path(guideFolder);
			path << '/' << candidates[j];
			if (candidates[j].Length() > 0 && BEntry(path.String()).IsDirectory())
				return candidates[j];
		}
	}
	return "en";
}


HandbookIndex::HandbookIndex()
	:
	fLoaded(false)
{
}


void
HandbookIndex::Load(const char* folder)
{
	if (fLoaded)
		return;
	_Read(folder);
	fLoaded = true;
}


void
HandbookIndex::_Read(const char* folder)
{
	BDirectory directory(folder);
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		BPath path(&entry);
		if (entry.IsDirectory()) {
			_Read(path.Path());
			continue;
		}
		const char* name = path.Leaf();
		size_t length = strlen(name);
		if (length < 6 || strcasecmp(name + length - 5, ".html") != 0)
			continue;
		BFile file(path.Path(), B_READ_ONLY);
		off_t size;
		if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK || size <= 0
			|| size > 4 * 1024 * 1024)
			continue;
		BString html;
		char* buffer = html.LockBuffer(size + 1);
		ssize_t got = file.Read(buffer, size);
		buffer[got > 0 ? got : 0] = '\0';
		html.UnlockBuffer(got > 0 ? got : 0);

		HandbookDocument document;
		document.SetTo(html.String());
		Page page;
		page.path = path.Path();
		page.title = document.Title();
		page.text = document.PlainText();
		fPages.push_back(page);
	}
}


void
HandbookIndex::Search(const char* words, std::vector<HandbookHit>& hits, int32 maxHits) const
{
	for (size_t i = 0; i < fPages.size(); i++) {
		if (!HandbookMatches(fPages[i].title, fPages[i].text, words))
			continue;
		HandbookHit hit;
		hit.path = fPages[i].path;
		hit.title = fPages[i].title;
		hit.snippet = HandbookSnippet(HandbookBody(fPages[i].title, fPages[i].text), words, 120);
		hit.score = HandbookScore(fPages[i].title, fPages[i].text, words);
		hits.push_back(hit);
	}
	// the best first; pages with the same score in the order of their titles
	std::sort(hits.begin(), hits.end(), [](const HandbookHit& a, const HandbookHit& b) {
		if (a.score != b.score)
			return a.score > b.score;
		return a.title < b.title;
	});
	if (static_cast<int32>(hits.size()) > maxHits)
		hits.resize(maxHits);
}


HandbookIndex&
TheHandbookIndex()
{
	static BLocker sLock("handbook index");
	static HandbookIndex sIndex;
	// one search at a time reads the pages; the others wait for them
	AutoLocker<BLocker> lock(sLock);
	if (!sIndex.IsLoaded()) {
		std::vector<BString> languages;
		BMessage preferred;
		if (BLocaleRoster::Default()->GetPreferredLanguages(&preferred) == B_OK) {
			BString language;
			for (int32 i = 0; preferred.FindString("language", i, &language) == B_OK; i++)
				languages.push_back(language);
		}
		BString folder(kHandbookFolder);
		folder << '/' << HandbookFolderFor(kHandbookFolder, languages);
		sIndex.Load(folder.String());
	}
	return sIndex;
}
