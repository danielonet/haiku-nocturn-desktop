/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HandbookWindow.h"

#include <string.h>
#include <strings.h>

#include <utility>

#include <Alert.h>
#include <Application.h>
#include <File.h>
#include <Font.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollView.h>
#include <StringView.h>

#include "HandbookIndex.h"
#include "NocturneDrawing.h"
#include "NocturneScreenFit.h"

using Nocturne::CardColor;
using Nocturne::MixColor;


enum {
	kMsgLoad = 'hbld',
	kMsgBack = 'hbbk',
	kMsgForward = 'hbfw'
};

static const float kBodySize = 14;
static const int32 kMostBytes = 4 * 1024 * 1024;

static BMessenger sOpenWindow;


// One stretch of the text and how it is drawn.
struct Piece {
	int32 start;
	int32 end;
	BFont font;
	rgb_color color;
};


HandbookWindow::HandbookWindow()
	:
	BWindow(BRect(0, 0, 779, 639), "Haiku User Guide", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fIndex(-1)
{
	fText = new HandbookTextView(BMessenger(this));
	fText->SetInsets(44, 28, 44, 28);
	BScrollView* scroll = new BScrollView("handbook scroll", fText, 0, false, true,
		B_NO_BORDER);

	fBack = new BButton("back", "Back", new BMessage(kMsgBack));
	fForward = new BButton("forward", "Forward", new BMessage(kMsgForward));
	BStringView* label = new BStringView("label", "Haiku User Guide");
	label->SetHighColor(MixColor(ui_color(B_PANEL_TEXT_COLOR), ui_color(B_PANEL_BACKGROUND_COLOR),
		45));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS, 8, B_USE_WINDOW_INSETS, 8)
			.Add(fBack)
			.Add(fForward)
			.AddGlue()
			.Add(label)
		.End()
		.Add(scroll);

	AddShortcut(B_LEFT_ARROW, B_COMMAND_KEY, new BMessage(kMsgBack));
	AddShortcut(B_RIGHT_ARROW, B_COMMAND_KEY, new BMessage(kMsgForward));
	AddShortcut(B_ESCAPE, 0, new BMessage(B_QUIT_REQUESTED));
	AddShortcut('W', B_COMMAND_KEY, new BMessage(B_QUIT_REQUESTED));

	CenterOnScreen();
	_UpdateButtons();

	Nocturne::FitWindowToScreen(this);
}


void
HandbookWindow::OpenPage(const char* path, const char* words)
{
	BMessage message(kMsgLoad);
	message.AddString("path", path);
	message.AddString("words", words);
	if (sOpenWindow.IsValid() && sOpenWindow.SendMessage(&message) == B_OK)
		return;

	HandbookWindow* window = new HandbookWindow();
	sOpenWindow = BMessenger(window);
	window->Show();
	window->PostMessage(&message);
}


void
HandbookWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgLoad:
			_Load(message->GetString("path", ""), message->GetString("words", ""), true);
			// the window may be behind the others when it was already open
			if (IsMinimized())
				Minimize(false);
			Activate();
			break;
		case kMsgHandbookLink:
			_Follow(message->GetString("target", ""));
			break;
		case kMsgBack:
			_Step(-1);
			break;
		case kMsgForward:
			_Step(1);
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


void
HandbookWindow::_Load(const char* path, const char* words, bool record)
{
	BFile file(path, B_READ_ONLY);
	off_t size;
	if (file.InitCheck() != B_OK || file.GetSize(&size) != B_OK || size <= 0
		|| size > kMostBytes) {
		BString text("This page of the User Guide cannot be opened:\n");
		text << path;
		BAlert* alert = new BAlert("Handbook", text.String(), "OK", NULL, NULL,
			B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->Go(NULL);
		return;
	}
	BString html;
	char* buffer = html.LockBuffer(size + 1);
	ssize_t got = file.Read(buffer, size);
	buffer[got > 0 ? got : 0] = '\0';
	html.UnlockBuffer(got > 0 ? got : 0);

	fDocument.SetTo(html.String());
	if (record) {
		// a new page cuts off whatever was ahead of this one
		if (fIndex + 1 < static_cast<int32>(fHistory.size()))
			fHistory.resize(fIndex + 1);
		fHistory.push_back(path);
		fIndex = fHistory.size() - 1;
	}

	BString title(fDocument.Title());
	if (title.Length() == 0)
		title = "Haiku User Guide";
	SetTitle(title.String());
	_Render(words);
	_UpdateButtons();
}


// The page as one text, with the font and color of each stretch of it set afterwards: the
// headings, the code, the links and the words that were searched for.
void
HandbookWindow::_Render(const char* words)
{
	rgb_color background = CardColor();
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color link = ui_color(B_LINK_TEXT_COLOR);

	BString all;
	std::vector<Piece> pieces;
	std::vector<std::pair<std::pair<int32, int32>, BString> > links;
	for (int32 i = 0; i < fDocument.CountBlocks(); i++) {
		const HandbookBlock& block = fDocument.BlockAt(i);
		if (i > 0) {
			// list items follow each other closely; everything else has a blank line between
			bool list = block.kind == kHandbookListItem
				&& fDocument.BlockAt(i - 1).kind == kHandbookListItem;
			all << (list ? "\n" : "\n\n");
		}

		float size = kBodySize;
		uint16 face = B_REGULAR_FACE;
		switch (block.kind) {
			case kHandbookHeading1:
				size = 26;
				face = B_BOLD_FACE;
				break;
			case kHandbookHeading2:
				size = 20;
				face = B_BOLD_FACE;
				break;
			case kHandbookHeading3:
				size = 16;
				face = B_BOLD_FACE;
				break;
			default:
				break;
		}

		if (block.kind == kHandbookListItem) {
			Piece bullet;
			bullet.start = all.Length();
			all << "\xe2\x80\xa2  ";
			bullet.end = all.Length();
			bullet.font = *be_plain_font;
			bullet.font.SetSize(size);
			bullet.color = accent;
			pieces.push_back(bullet);
		}

		for (size_t j = 0; j < block.runs.size(); j++) {
			const HandbookRun& run = block.runs[j];
			Piece piece;
			piece.start = all.Length();
			all << run.text;
			piece.end = all.Length();
			bool code = block.kind == kHandbookCode || (run.style & kRunCode) != 0;
			piece.font = code ? *be_fixed_font : *be_plain_font;
			piece.font.SetSize(code ? size - 1 : size);
			uint16 runFace = face;
			if ((run.style & kRunBold) != 0)
				runFace = B_BOLD_FACE;
			if ((run.style & kRunItalic) != 0)
				runFace |= B_ITALIC_FACE;
			if ((run.style & kRunLink) != 0)
				runFace |= B_UNDERSCORE_FACE;
			if (runFace != B_REGULAR_FACE)
				piece.font.SetFace(runFace);
			piece.color = (run.style & kRunLink) != 0 ? link : text;
			pieces.push_back(piece);
			if ((run.style & kRunLink) != 0 && run.target.Length() > 0) {
				links.push_back(std::make_pair(std::make_pair(piece.start, piece.end),
					run.target));
			}
		}
	}

	fText->SetViewColor(background);
	fText->SetLowColor(background);
	fText->SetText(all.String());
	fText->ClearLinks();
	for (size_t i = 0; i < pieces.size(); i++) {
		if (pieces[i].end > pieces[i].start) {
			fText->SetFontAndColor(pieces[i].start, pieces[i].end, &pieces[i].font,
				B_FONT_ALL, &pieces[i].color);
		}
	}
	for (size_t i = 0; i < links.size(); i++)
		fText->AddLink(links[i].first.first, links[i].first.second, links[i].second.String());

	// the words that were searched for, wherever they are in the page
	BString list(words);
	list.Trim();
	int32 at = 0;
	while (list.Length() > 0 && at <= list.Length()) {
		int32 space = list.FindFirst(' ', at);
		if (space < 0)
			space = list.Length();
		BString word;
		list.CopyInto(word, at, space - at);
		at = space + 1;
		if (word.Length() == 0)
			continue;
		int32 found = 0;
		for (;;) {
			found = all.IFindFirst(word.String(), found);
			if (found < 0)
				break;
			fText->SetFontAndColor(found, found + word.Length(), NULL, 0, &accent);
			found += word.Length();
		}
	}

	fText->Select(0, 0);
	fText->ScrollTo(0, 0);
	fText->Invalidate();
}


// An address in a link of the page: another page of the guide opens here, an address on the
// web in the browser. Anything else, such as a picture, is not followed.
void
HandbookWindow::_Follow(const char* target)
{
	if (strncasecmp(target, "http://", 7) == 0 || strncasecmp(target, "https://", 8) == 0) {
		char* arguments[] = {const_cast<char*>(target)};
		be_roster->Launch("text/html", 1, arguments);
		return;
	}
	BString address(target);
	int32 fragment = address.FindFirst('#');
	if (fragment >= 0)
		address.Truncate(fragment);
	if (address.Length() == 0 || !address.IEndsWith(".html") || fIndex < 0)
		return;

	BPath current(fHistory[fIndex].String());
	BPath folder;
	if (current.GetParent(&folder) != B_OK)
		return;
	BPath page(folder.Path(), address.String(), true);
	// only pages of the guide: a link may not lead anywhere else on the disk
	if (page.InitCheck() != B_OK
		|| strncmp(page.Path(), kHandbookFolder, strlen(kHandbookFolder)) != 0)
		return;
	_Load(page.Path(), "", true);
}


void
HandbookWindow::_Step(int32 direction)
{
	int32 index = fIndex + direction;
	if (index < 0 || index >= static_cast<int32>(fHistory.size()))
		return;
	fIndex = index;
	_Load(fHistory[index].String(), "", false);
}


void
HandbookWindow::_UpdateButtons()
{
	fBack->SetEnabled(fIndex > 0);
	fForward->SetEnabled(fIndex >= 0 && fIndex + 1 < static_cast<int32>(fHistory.size()));
}
