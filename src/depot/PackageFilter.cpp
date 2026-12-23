/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PackageFilter.h"

#include <algorithm>
#include <string.h>

#include "NocturneWeatherParse.h"


namespace {

struct Category {
	const char*	code;
	const char*	title;
};

const Category kCategories[] = {
	{"audio", "Audio"},
	{"business", "Business"},
	{"development", "Development"},
	{"education", "Education"},
	{"fonts", "Fonts"},
	{"games", "Games"},
	{"graphics", "Graphics"},
	{"internetandnetwork", "Internet and network"},
	{"productivity", "Productivity"},
	{"scienceandmathematics", "Science and mathematics"},
	{"systemandutilities", "System and utilities"},
	{"video", "Video"}
};

const int32 kCategoryCount = sizeof(kCategories) / sizeof(kCategories[0]);


struct Match {
	int32	index;
	int32	score;
};


// The card with the better match first, then the more prominent one, then the title.
struct MatchOrder {
	MatchOrder(const std::vector<DepotPackage>& packages)
		:
		fPackages(packages)
	{
	}

	bool operator()(const Match& first, const Match& second) const
	{
		if (first.score != second.score)
			return first.score < second.score;
		const DepotPackage& left = fPackages[first.index];
		const DepotPackage& right = fPackages[second.index];
		if (left.prominence != right.prominence)
			return left.prominence < right.prominence;
		return Nocturne::FoldText(left.title.String()) < Nocturne::FoldText(right.title.String());
	}

	const std::vector<DepotPackage>&	fPackages;
};


// 0 when the title starts with the first word, 1 when the title has it, 2 when the name does, 3
// when only the summary does; -1 when a word is nowhere.
int32
SearchScore(const DepotPackage& package, const std::vector<BString>& words)
{
	for (size_t i = 0; i < words.size(); i++) {
		if (package.searchText.FindFirst(words[i]) < 0)
			return -1;
	}
	BString title = Nocturne::FoldText(package.title.String());
	if (title.FindFirst(words[0]) == 0)
		return 0;
	if (title.FindFirst(words[0]) > 0)
		return 1;
	if (Nocturne::FoldText(package.name.String()).FindFirst(words[0]) >= 0)
		return 2;
	return 3;
}


void
SplitWords(const BString& text, std::vector<BString>& words)
{
	BString folded = Nocturne::FoldText(text.String());
	int32 position = 0;
	while (position < folded.Length()) {
		int32 space = folded.FindFirst(' ', position);
		if (space < 0)
			space = folded.Length();
		if (space > position) {
			BString word;
			folded.CopyInto(word, position, space - position);
			words.push_back(word);
		}
		position = space + 1;
	}
}

}	// namespace


static bool
EndsWith(const BString& text, const char* suffix)
{
	int32 offset = text.Length() - static_cast<int32>(strlen(suffix));
	return offset >= 0 && text.FindLast(suffix) == offset;
}


int32
KindOf(const char* name, bool desktop, bool hasCategory)
{
	BString text(name);
	if (EndsWith(text, "_devel") || EndsWith(text, "_doc"))
		return kKindDevelopment;
	if (EndsWith(text, "_debuginfo") || EndsWith(text, "_source"))
		return kKindDebug;
	return desktop || hasCategory ? kKindApplication : kKindLibrary;
}


const char*
KindTitle(int32 kind)
{
	switch (kind) {
		case kKindApplication:
			return "Application";
		case kKindLibrary:
			return "Library or tool";
		case kKindDevelopment:
			return "Development files";
		case kKindDebug:
			return "Debug information";
	}
	return "";
}


void
FindPackages(const std::vector<DepotPackage>& packages, const PackageQuery& query,
	const std::set<BString>& installed, std::vector<int32>& found)
{
	found.clear();
	std::vector<BString> words;
	SplitWords(query.text, words);
	std::vector<Match> matches;

	for (size_t index = 0; index < packages.size(); index++) {
		const DepotPackage& package = packages[index];
		if (query.category.Length() > 0 && package.category != query.category)
			continue;
		if ((query.kinds & (1 << package.kind)) == 0)
			continue;
		if (query.nativeOnly && !package.nativeDesktop)
			continue;

		Match match = {static_cast<int32>(index), 0};
		if (!words.empty()) {
			match.score = SearchScore(package, words);
			if (match.score < 0)
				continue;
			if (query.section == kSectionInstalled && installed.count(package.name) == 0)
				continue;
		} else {
			switch (query.section) {
				case kSectionFeatured:
					if (package.prominence >= 1000)
						continue;
					break;

				case kSectionInstalled:
					if (installed.count(package.name) == 0)
						continue;
					break;

				default:
					break;
			}
		}
		matches.push_back(match);
	}

	if (!words.empty() || query.section == kSectionFeatured) {
		std::sort(matches.begin(), matches.end(), MatchOrder(packages));
	} else {
		// by title for the other sections
		std::vector<std::pair<BString, int32> > titles;
		for (size_t i = 0; i < matches.size(); i++) {
			titles.push_back(std::make_pair(
				Nocturne::FoldText(packages[matches[i].index].title.String()),
				matches[i].index));
		}
		std::sort(titles.begin(), titles.end());
		for (size_t i = 0; i < titles.size(); i++)
			found.push_back(titles[i].second);
		return;
	}
	for (size_t i = 0; i < matches.size(); i++)
		found.push_back(matches[i].index);
}


int32
CountCategories()
{
	return kCategoryCount;
}


const char*
CategoryCode(int32 index)
{
	if (index < 0 || index >= kCategoryCount)
		return "";
	return kCategories[index].code;
}


const char*
CategoryTitle(const char* code)
{
	for (int32 i = 0; i < kCategoryCount; i++) {
		if (strcmp(kCategories[i].code, code) == 0)
			return kCategories[i].title;
	}
	return "";
}
