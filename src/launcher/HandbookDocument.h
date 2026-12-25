/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HANDBOOK_DOCUMENT_H
#define HANDBOOK_DOCUMENT_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


enum HandbookBlockKind {
	kHandbookHeading1,
	kHandbookHeading2,
	kHandbookHeading3,
	kHandbookParagraph,
	kHandbookListItem,
	kHandbookCode
};

enum {
	kRunBold = 0x01,
	kRunItalic = 0x02,
	kRunCode = 0x04,
	kRunLink = 0x08
};


// A stretch of text with one style. A link keeps the address it points to.
struct HandbookRun {
	BString text;
	uint32 style;
	BString target;
};


// A heading, a paragraph, a list item or a block of code.
struct HandbookBlock {
	HandbookBlockKind kind;
	std::vector<HandbookRun> runs;

	BString Text() const;
};


// A page of Haiku's User Guide, read from its HTML into blocks that a window can draw in its
// own design. Only the content of the page is kept: not the banner, the language menu or the
// links to the next and previous page.
class HandbookDocument {
public:
								HandbookDocument();

			void				SetTo(const char* html);

			const BString&		Title() const { return fTitle; }
			int32				CountBlocks() const { return fBlocks.size(); }
			const HandbookBlock&	BlockAt(int32 index) const { return fBlocks[index]; }

			// All the text of the page in one line, for searching it.
			BString				PlainText() const;

private:
			void				_Parse(const BString& html);
			void				_Text(const BString& text);
			void				_Tag(const BString& tag);
			void				_Start(HandbookBlockKind kind);
			void				_End();

			BString				fTitle;
			std::vector<HandbookBlock>	fBlocks;
			bool				fInBlock;
			HandbookBlockKind	fKind;
			std::vector<HandbookRun>	fRuns;
			int32				fBold;
			int32				fItalic;
			int32				fCode;
			bool				fPreformatted;
			BString				fLinkTarget;
			int32				fSkip;
};


// The text of an HTML entity such as "amp" or "#8212", as UTF-8. Empty when it is not known.
BString DecodeHtmlEntity(const char* name);


#endif	// HANDBOOK_DOCUMENT_H
