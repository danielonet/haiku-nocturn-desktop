/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HandbookDocument.h"

#include <ctype.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>


static void
AppendUtf8(BString& text, uint32 character)
{
	if (character < 0x80)
		text << static_cast<char>(character);
	else if (character < 0x800) {
		text << static_cast<char>(0xc0 | (character >> 6))
			<< static_cast<char>(0x80 | (character & 0x3f));
	} else if (character < 0x10000) {
		text << static_cast<char>(0xe0 | (character >> 12))
			<< static_cast<char>(0x80 | ((character >> 6) & 0x3f))
			<< static_cast<char>(0x80 | (character & 0x3f));
	} else {
		text << static_cast<char>(0xf0 | (character >> 18))
			<< static_cast<char>(0x80 | ((character >> 12) & 0x3f))
			<< static_cast<char>(0x80 | ((character >> 6) & 0x3f))
			<< static_cast<char>(0x80 | (character & 0x3f));
	}
}


BString
DecodeHtmlEntity(const char* name)
{
	static const struct {
		const char* name;
		uint32 character;
	} kNamed[] = {{"amp", '&'}, {"lt", '<'}, {"gt", '>'}, {"quot", '"'}, {"apos", '\''},
		{"nbsp", ' '}, {"laquo", 0xab}, {"raquo", 0xbb}, {"mdash", 0x2014}, {"ndash", 0x2013},
		{"hellip", 0x2026}, {"copy", 0xa9}, {"middot", 0xb7}, {"bull", 0x2022},
		{"rarr", 0x2192}, {"larr", 0x2190}, {"times", 0xd7}, {"lsquo", 0x2018},
		{"rsquo", 0x2019}, {"ldquo", 0x201c}, {"rdquo", 0x201d}};

	BString text;
	if (name[0] == '#') {
		uint32 character = name[1] == 'x' || name[1] == 'X'
			? strtoul(name + 2, NULL, 16) : strtoul(name + 1, NULL, 10);
		if (character > 0)
			AppendUtf8(text, character);
		return text;
	}
	for (size_t i = 0; i < sizeof(kNamed) / sizeof(kNamed[0]); i++) {
		if (strcmp(kNamed[i].name, name) == 0) {
			AppendUtf8(text, kNamed[i].character);
			break;
		}
	}
	return text;
}


// The text with its entities replaced. An "&" that starts no known entity stays as it is.
static BString
DecodeText(const BString& raw)
{
	BString text;
	const char* data = raw.String();
	int32 length = raw.Length();
	for (int32 i = 0; i < length; i++) {
		if (data[i] == '&') {
			int32 end = i + 1;
			while (end < length && end - i < 12 && data[end] != ';' && data[end] != '&'
				&& !isspace(static_cast<unsigned char>(data[end])))
				end++;
			if (end < length && data[end] == ';') {
				BString name(data + i + 1, end - i - 1);
				BString decoded = DecodeHtmlEntity(name.String());
				if (decoded.Length() > 0) {
					text << decoded;
					i = end;
					continue;
				}
			}
		}
		text << data[i];
	}
	return text;
}


// The value of an attribute in the text of a tag: href="x.html" gives x.html.
static BString
AttributeValue(const BString& tag, const char* name)
{
	BString pattern;
	pattern << name << "=";
	int32 at = 0;
	for (;;) {
		at = tag.IFindFirst(pattern.String(), at);
		if (at < 0)
			return BString();
		// the whole name, not the end of a longer one such as data-href
		if (at > 0 && !isspace(static_cast<unsigned char>(tag[at - 1])))
			at += pattern.Length();
		else
			break;
	}
	at += pattern.Length();
	char quote = tag[at];
	if (quote != '"' && quote != '\'')
		return BString();
	int32 end = tag.FindFirst(quote, at + 1);
	if (end < 0)
		return BString();
	BString value;
	tag.CopyInto(value, at + 1, end - at - 1);
	return value;
}


BString
HandbookBlock::Text() const
{
	BString text;
	for (size_t i = 0; i < runs.size(); i++)
		text << runs[i].text;
	return text;
}


HandbookDocument::HandbookDocument()
	:
	fInBlock(false),
	fKind(kHandbookParagraph),
	fBold(0),
	fItalic(0),
	fCode(0),
	fPreformatted(false),
	fSkip(0)
{
}


void
HandbookDocument::SetTo(const char* html)
{
	fTitle = "";
	fBlocks.clear();
	fRuns.clear();
	fInBlock = false;
	fBold = fItalic = fCode = fSkip = 0;
	fPreformatted = false;
	fLinkTarget = "";

	BString page(html);

	// the title is in the head, which is not part of the content
	int32 titleStart = page.IFindFirst("<title>");
	int32 titleEnd = page.IFindFirst("</title>");
	if (titleStart >= 0 && titleEnd > titleStart) {
		BString title;
		page.CopyInto(title, titleStart + 7, titleEnd - titleStart - 7);
		fTitle = DecodeText(title);
		fTitle.Trim();
	}

	// the content of the page: after the banner and the language menu, before the links to the
	// next page at the bottom
	BString content = page;
	int32 start = page.FindFirst("id=\"content\"");
	if (start >= 0) {
		start = page.FindFirst('>', start);
		int32 end = page.FindLast("<div class=\"nav\"");
		if (start >= 0) {
			if (end <= start)
				end = page.Length();
			page.CopyInto(content, start + 1, end - start - 1);
		}
	} else {
		int32 body = page.IFindFirst("<body");
		if (body >= 0) {
			body = page.FindFirst('>', body);
			if (body >= 0)
				page.CopyInto(content, body + 1, page.Length() - body - 1);
		}
	}
	_Parse(content);
	_End();

	if (fTitle.Length() == 0 && fBlocks.size() > 0)
		fTitle = fBlocks[0].Text();
}


BString
HandbookDocument::PlainText() const
{
	BString text;
	for (size_t i = 0; i < fBlocks.size(); i++) {
		if (text.Length() > 0)
			text << ' ';
		text << fBlocks[i].Text();
	}
	return text;
}


void
HandbookDocument::_Parse(const BString& html)
{
	const char* data = html.String();
	int32 length = html.Length();
	int32 i = 0;
	while (i < length) {
		if (data[i] == '<') {
			// a comment ends with "-->", whatever is in it
			if (strncmp(data + i, "<!--", 4) == 0) {
				int32 end = html.FindFirst("-->", i + 4);
				i = end < 0 ? length : end + 3;
				continue;
			}
			int32 end = html.FindFirst('>', i);
			if (end < 0)
				break;
			BString tag(data + i + 1, end - i - 1);
			_Tag(tag);
			i = end + 1;
		} else {
			int32 end = html.FindFirst('<', i);
			if (end < 0)
				end = length;
			if (fSkip == 0)
				_Text(BString(data + i, end - i));
			i = end;
		}
	}
}


void
HandbookDocument::_Text(const BString& raw)
{
	BString text = DecodeText(raw);
	if (!fPreformatted) {
		// white space is one space, and none at the start of a block
		BString collapsed;
		bool space = !fInBlock || fRuns.empty()
			|| (fRuns.back().text.Length() > 0
				&& isspace(static_cast<unsigned char>(
					fRuns.back().text[fRuns.back().text.Length() - 1])));
		for (int32 i = 0; i < text.Length(); i++) {
			if (isspace(static_cast<unsigned char>(text[i]))) {
				if (!space)
					collapsed << ' ';
				space = true;
			} else {
				collapsed << text[i];
				space = false;
			}
		}
		text = collapsed;
	}
	if (text.Length() == 0)
		return;
	if (!fInBlock)
		_Start(kHandbookParagraph);

	uint32 style = 0;
	if (fBold > 0)
		style |= kRunBold;
	if (fItalic > 0)
		style |= kRunItalic;
	if (fCode > 0 || fPreformatted)
		style |= kRunCode;
	if (fLinkTarget.Length() > 0)
		style |= kRunLink;
	if (!fRuns.empty() && fRuns.back().style == style && fRuns.back().target == fLinkTarget) {
		fRuns.back().text << text;
		return;
	}
	HandbookRun run;
	run.text = text;
	run.style = style;
	run.target = fLinkTarget;
	fRuns.push_back(run);
}


void
HandbookDocument::_Tag(const BString& raw)
{
	if (raw.Length() == 0 || raw[0] == '!' || raw[0] == '?')
		return;
	bool closing = raw[0] == '/';
	BString name;
	int32 i = closing ? 1 : 0;
	while (i < raw.Length() && !isspace(static_cast<unsigned char>(raw[i])) && raw[i] != '/')
		name << static_cast<char>(tolower(static_cast<unsigned char>(raw[i++])));

	if (name == "script" || name == "style" || name == "head") {
		fSkip += closing ? (fSkip > 0 ? -1 : 0) : 1;
		return;
	}
	if (fSkip > 0)
		return;

	if (name == "h1" || name == "h2" || name == "h3" || name == "h4" || name == "h5"
		|| name == "h6") {
		_End();
		if (!closing) {
			_Start(name == "h1" ? kHandbookHeading1
				: name == "h2" ? kHandbookHeading2 : kHandbookHeading3);
		}
	} else if (name == "p" || name == "div" || name == "ul" || name == "ol" || name == "table"
		|| name == "tr" || name == "dl" || name == "dt" || name == "dd" || name == "blockquote") {
		_End();
		if (!closing && (name == "dd" || name == "dt"))
			_Start(kHandbookParagraph);
	} else if (name == "li") {
		_End();
		if (!closing)
			_Start(kHandbookListItem);
	} else if (name == "pre") {
		_End();
		fPreformatted = !closing;
		if (!closing)
			_Start(kHandbookCode);
	} else if (name == "br") {
		if (fInBlock) {
			HandbookRun run;
			run.text = "\n";
			run.style = 0;
			fRuns.push_back(run);
		}
	} else if (name == "td" || name == "th") {
		// the cells of a row follow each other, with a gap between them
		if (!closing && fInBlock && !fRuns.empty()) {
			HandbookRun run;
			run.text = "    ";
			run.style = 0;
			fRuns.push_back(run);
		}
	} else if (name == "b" || name == "strong") {
		fBold += closing ? (fBold > 0 ? -1 : 0) : 1;
	} else if (name == "i" || name == "em" || name == "cite") {
		fItalic += closing ? (fItalic > 0 ? -1 : 0) : 1;
	} else if (name == "code" || name == "tt" || name == "kbd" || name == "samp") {
		fCode += closing ? (fCode > 0 ? -1 : 0) : 1;
	} else if (name == "a") {
		if (closing)
			fLinkTarget = "";
		else
			fLinkTarget = AttributeValue(raw, "href");
	}
}


void
HandbookDocument::_Start(HandbookBlockKind kind)
{
	_End();
	fInBlock = true;
	fKind = kind;
	fRuns.clear();
}


void
HandbookDocument::_End()
{
	if (!fInBlock)
		return;
	fInBlock = false;
	// a block with nothing in it but white space is not a block
	bool any = false;
	for (size_t i = 0; i < fRuns.size(); i++) {
		for (int32 j = 0; j < fRuns[i].text.Length(); j++) {
			if (!isspace(static_cast<unsigned char>(fRuns[i].text[j])))
				any = true;
		}
	}
	if (any) {
		if (!fPreformatted) {
			// no white space at the end of the block
			HandbookRun& last = fRuns.back();
			while (last.text.Length() > 0
				&& isspace(static_cast<unsigned char>(last.text[last.text.Length() - 1])))
				last.text.Truncate(last.text.Length() - 1);
		}
		HandbookBlock block;
		block.kind = fKind;
		block.runs = fRuns;
		fBlocks.push_back(block);
	}
	fRuns.clear();
}
