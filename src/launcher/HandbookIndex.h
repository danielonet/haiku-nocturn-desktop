/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HANDBOOK_INDEX_H
#define HANDBOOK_INDEX_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


// The folder of Haiku's User Guide, with a folder for each language in it.
extern const char* const kHandbookFolder;

// One page of the User Guide that matches what a person typed.
struct HandbookHit {
	BString path;
	BString title;
	// the words of the page around the first match
	BString snippet;
	int32 score;
};


// Words are separated by spaces. A page matches when every word is in its text, whatever the
// case. A word in the title counts more than one in the text.
bool HandbookMatches(const BString& title, const BString& text, const char* words);
int32 HandbookScore(const BString& title, const BString& text, const char* words);

// The text of a page without its title at the start, where the page repeats it as a heading.
BString HandbookBody(const BString& title, const BString& text);

// About "width" letters of the text around the first of the words that is found, with "..." where
// the text goes on.
BString HandbookSnippet(const BString& text, const char* words, int32 width);

// The folder with the pages in the language of the person, from the folder of the User Guide
// ("en", "de", "pt_BR"...). "en" when there is no folder for any of the languages.
BString HandbookFolderFor(const char* guideFolder, const std::vector<BString>& languages);


// All the pages of the User Guide, read once.
class HandbookIndex {
public:
								HandbookIndex();

			// Reads every page in the folder and below it. Does nothing the second time.
			void				Load(const char* folder);
			bool				IsLoaded() const { return fLoaded; }

			void				Search(const char* words, std::vector<HandbookHit>& hits,
									int32 maxHits) const;
			int32				CountPages() const { return fPages.size(); }

private:
			struct Page {
				BString path;
				BString title;
				BString text;
			};

			void				_Read(const char* folder);

			std::vector<Page>	fPages;
			bool				fLoaded;
};


// The index for the User Guide of this computer, loaded when it is first asked for.
HandbookIndex& TheHandbookIndex();


#endif	// HANDBOOK_INDEX_H
