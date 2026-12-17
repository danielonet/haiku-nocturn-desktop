/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Updates: the window behind the update mark in the top bar. It checks what has a newer
// version (see NocturneUpdates.h), shows one card for each package with its icon, a summary and
// the version change, and installs one package or all of them with "pkgman update -y".

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <set>
#include <vector>

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <Message.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <ScrollBar.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "NocturneLog.h"
#include "NocturneUpdates.h"


using namespace Nocturne;


static const char* const kSignature = "application/x-vnd.Nocturne-Updates";

static const uint32 kMsgCheck = 'upck';
static const uint32 kMsgChecked = 'upcd';
static const uint32 kMsgUpdateAll = 'upal';
static const uint32 kMsgUpdateOne = 'upon';
static const uint32 kMsgLine = 'upln';
static const uint32 kMsgInstallDone = 'upid';
static const uint32 kMsgFilter = 'upfl';

static const int32 kFilterAll = -1;

static const float kCardRadius = 8;
static const float kTileRadius = 6;
static const float kButtonRadius = 4;

enum CardState {
	kCardIdle,
	kCardQueued,
	kCardDownloaded,
	kCardInstalled,
	kCardFailed
};

enum WindowState {
	kStateChecking,
	kStateReady,
	kStateInstalling
};


static const char*
KindName(int32 kind)
{
	switch (kind) {
		case kUpdateApplication:
			return "Apps";
		case kUpdateSystem:
			return "System";
		case kUpdateTool:
			return "Tools";
		case kUpdateLibrary:
			return "Libraries";
	}
	return "Other";
}


// A color a little way toward white on a dark panel and toward black on a light one; the system
// tints are too strong for the surface of a card.
static rgb_color
Surface(rgb_color background, float amount)
{
	uint8 target = background.Brightness() < 127 ? 255 : 0;
	rgb_color color = background;
	color.red = static_cast<uint8>(background.red + (target - background.red) * amount);
	color.green = static_cast<uint8>(background.green + (target - background.green) * amount);
	color.blue = static_cast<uint8>(background.blue + (target - background.blue) * amount);
	return color;
}


static bool
IsDark(rgb_color color)
{
	return color.Brightness() < 127;
}


// Splits text into at most maxLines lines that fit width; the last one ends in an ellipsis when
// there is more.
static void
WrapText(const BFont& font, const BString& text, float width, int32 maxLines,
	std::vector<BString>& lines)
{
	lines.clear();
	BString current;
	int32 position = 0;
	while (position < text.Length()) {
		int32 space = text.FindFirst(' ', position);
		if (space < 0)
			space = text.Length();
		BString word;
		text.CopyInto(word, position, space - position);
		position = space + 1;

		BString attempt = current;
		if (attempt.Length() > 0)
			attempt << " ";
		attempt << word;
		if (font.StringWidth(attempt.String()) <= width || current.Length() == 0) {
			current = attempt;
			continue;
		}
		lines.push_back(current);
		current = word;
		if (static_cast<int32>(lines.size()) == maxLines - 1) {
			// the rest goes on the last line and is cut there
			BString rest = current;
			if (position < text.Length()) {
				rest << " ";
				BString tail;
				text.CopyInto(tail, position, text.Length() - position);
				rest << tail;
			}
			font.TruncateString(&rest, B_TRUNCATE_END, width);
			lines.push_back(rest);
			return;
		}
	}
	if (current.Length() > 0)
		lines.push_back(current);
}


// The file called name (ignoring case) in folder. A package that ships several files puts its
// application in a folder of the same name, so a folder is searched one level down.
static bool
FindFile(const BPath& folder, const char* name, entry_ref& ref, bool inside = false)
{
	BDirectory directory(folder.Path());
	BEntry entry;
	while (directory.GetNextEntry(&entry) == B_OK) {
		char fileName[B_FILE_NAME_LENGTH];
		if (entry.GetName(fileName) != B_OK || strcasecmp(fileName, name) != 0)
			continue;
		if (!entry.IsDirectory())
			return entry.GetRef(&ref) == B_OK;
		BPath subfolder;
		if (!inside && entry.GetPath(&subfolder) == B_OK && FindFile(subfolder, name, ref, true))
			return true;
	}
	return false;
}


// The icon of the installed application, or the package icon when the package has none.
static BBitmap*
LoadIcon(const UpdateItem& item)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);

	// the application's own name first, then the package's: "app:webpositive" is the file
	// WebPositive, and a package called vision holds the application Vision
	BString names[2] = {item.applicationName, item.name};
	const directory_which folders[] = {B_SYSTEM_APPS_DIRECTORY, B_SYSTEM_PREFERENCES_DIRECTORY};
	for (int32 n = 0; n < 2; n++) {
		if (names[n].Length() == 0)
			continue;
		for (size_t i = 0; i < sizeof(folders) / sizeof(folders[0]); i++) {
			BPath path;
			entry_ref ref;
			if (find_directory(folders[i], &path) == B_OK
				&& FindFile(path, names[n].String(), ref)
				&& BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) == B_OK)
				return icon;
		}
	}

	BMimeType type("application/x-vnd.haiku-package");
	if (type.GetIcon(icon, B_LARGE_ICON) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


struct Card {
	UpdateItem item;
	BBitmap* icon;
	int32 state;
};


struct CheckJob {
	BMessenger target;
};


static int32
CheckThread(void* data)
{
	CheckJob* job = static_cast<CheckJob*>(data);
	std::vector<UpdateItem>* items = new std::vector<UpdateItem>;
	BString error;
	status_t status = CheckForUpdates(*items, error);
	BMessage done(kMsgChecked);
	done.AddPointer("items", items);
	done.AddInt32("status", status);
	done.AddString("error", error);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}


struct InstallJob {
	BMessenger target;
	BString command;
};


static int32
InstallThread(void* data)
{
	InstallJob* job = static_cast<InstallJob*>(data);
	int32 result = -1;
	FILE* pipe = popen(job->command.String(), "r");
	if (pipe != NULL) {
		char buffer[1024];
		while (fgets(buffer, sizeof(buffer), pipe) != NULL) {
			BMessage line(kMsgLine);
			line.AddString("line", buffer);
			job->target.SendMessage(&line);
		}
		result = pclose(pipe);
	}
	BMessage done(kMsgInstallDone);
	done.AddInt32("result", result);
	job->target.SendMessage(&done);
	delete job;
	return 0;
}


// The line of text above the cards: what is going on, and a bar while installing.
class HeaderView : public BView {
public:
	HeaderView()
		:
		BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fProgress(-1)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(300, 76));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 76));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 76));
	}

	void
	SetText(const char* title, const char* subtitle, float progress)
	{
		fTitle = title;
		fSubtitle = subtitle;
		fProgress = progress;
		Invalidate();
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color dim = tint_color(text, IsDark(background) ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT);

		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		BRect tile(14, 14, 58, 58);
		SetHighColor(Surface(background, 0.1f));
		FillRoundRect(tile, kTileRadius, kTileRadius);
		SetHighColor(accent);
		float centerX = (tile.left + tile.right) / 2;
		FillRect(BRect(centerX - 3, tile.top + 9, centerX + 3, tile.top + 24));
		FillTriangle(BPoint(centerX - 11, tile.top + 22), BPoint(centerX + 11, tile.top + 22),
			BPoint(centerX, tile.top + 34));
		FillRect(BRect(centerX - 12, tile.top + 36, centerX + 12, tile.top + 37));

		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size() * 1.5f);
		SetFont(&font);
		SetHighColor(text);
		DrawString(fTitle.String(), BPoint(72, 34));

		SetFont(be_plain_font);
		SetHighColor(dim);
		DrawString(fSubtitle.String(), BPoint(72, 54));

		if (fProgress >= 0) {
			// the bar of the design: a dark rounded track with an amber fill
			BRect track(14, Bounds().bottom - 11, Bounds().right - 14, Bounds().bottom - 3);
			SetHighColor(text.red, text.green, text.blue, 14);
			FillRoundRect(track, 4, 4);
			float width = std::max(track.Height(), track.Width() * std::min(fProgress, 1.0f));
			SetHighColor(accent);
			FillRoundRect(BRect(track.left, track.top, track.left + width, track.bottom), 4, 4);
			SetHighColor(mix_color(background, text, 70));
			StrokeRoundRect(track.InsetByCopy(0.5f, 0.5f), 4, 4);
		}
	}

private:
	BString fTitle;
	BString fSubtitle;
	float fProgress;
};


// The row of filters: All, Apps, System and so on, each with its count.
class ChipsView : public BView {
public:
	ChipsView()
		:
		BView("chips", B_WILL_DRAW),
		fCurrent(kFilterAll)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(300, 34));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 34));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 34));
	}

	void
	SetCounts(int32 total, const int32* perKind)
	{
		fChips.clear();
		Chip all = {kFilterAll, BString("All ") << total, BRect()};
		fChips.push_back(all);
		for (int32 kind = 0; kind <= kUpdateOther; kind++) {
			if (perKind[kind] == 0)
				continue;
			Chip chip = {kind, BString(KindName(kind)) << " " << perKind[kind], BRect()};
			fChips.push_back(chip);
		}
		bool present = false;
		for (size_t i = 0; i < fChips.size(); i++)
			present = present || fChips[i].filter == fCurrent;
		if (!present)
			fCurrent = kFilterAll;
		Invalidate();
	}

	int32
	Current() const
	{
		return fCurrent;
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		font_height height;
		be_plain_font->GetHeight(&height);

		// one rounded track with a line between the segments, the current
		// segment lifted inside it
		float x = 14;
		for (size_t i = 0; i < fChips.size(); i++) {
			float width = be_plain_font->StringWidth(fChips[i].label.String()) + 24;
			fChips[i].frame = BRect(x, 5, x + width, 27);
			x += width;
		}
		if (fChips.empty())
			return;

		BRect track(14, 5, x, 27);
		SetHighColor(text.red, text.green, text.blue, 10);
		FillRoundRect(track, kButtonRadius, kButtonRadius);
		SetHighColor(tint_color(background, B_DARKEN_2_TINT));
		StrokeRoundRect(track, kButtonRadius, kButtonRadius);

		for (size_t i = 0; i < fChips.size(); i++) {
			BRect frame = fChips[i].frame;
			bool active = fChips[i].filter == fCurrent;
			if (active) {
				SetHighColor(text.red, text.green, text.blue, 28);
				FillRoundRect(frame.InsetByCopy(2, 2), kButtonRadius - 1, kButtonRadius - 1);
			} else if (i > 0 && fChips[i - 1].filter != fCurrent) {
				SetHighColor(tint_color(background, B_DARKEN_2_TINT));
				StrokeLine(BPoint(frame.left, frame.top + 4), BPoint(frame.left, frame.bottom - 4));
			}
			SetHighColor(text);
			DrawString(fChips[i].label.String(),
				BPoint(frame.left + 12, 16 + (height.ascent - height.descent) / 2));
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		for (size_t i = 0; i < fChips.size(); i++) {
			if (!fChips[i].frame.Contains(where))
				continue;
			fCurrent = fChips[i].filter;
			Invalidate();
			BMessage message(kMsgFilter);
			message.AddInt32("filter", fCurrent);
			Window()->PostMessage(&message);
			return;
		}
	}

private:
	struct Chip {
		int32 filter;
		BString label;
		BRect frame;
	};

	std::vector<Chip> fChips;
	int32 fCurrent;
};


static const float kMargin = 14;
static const float kGap = 10;
static const float kCardMinWidth = 230;
static const float kCardHeight = 132;


// The cards, laid out in as many columns as fit.
class CardsView : public BView {
public:
	CardsView()
		:
		BView("cards", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
		fFilter(kFilterAll)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	~CardsView()
	{
		_Clear();
	}

	void
	SetItems(const std::vector<UpdateItem>& items)
	{
		_Clear();
		for (size_t i = 0; i < items.size(); i++) {
			Card* card = new Card;
			card->item = items[i];
			card->icon = LoadIcon(items[i]);
			card->state = kCardIdle;
			fCards.push_back(card);
		}
		_Layout();
	}

	void
	SetFilter(int32 filter)
	{
		fFilter = filter;
		ScrollTo(0, 0);
		_Layout();
	}

	int32
	Filter() const
	{
		return fFilter;
	}

	std::vector<Card*>&
	Cards()
	{
		return fCards;
	}

	Card*
	Find(const BString& name)
	{
		for (size_t i = 0; i < fCards.size(); i++) {
			if (fCards[i]->item.name == name)
				return fCards[i];
		}
		return NULL;
	}

	virtual void
	FrameResized(float width, float height)
	{
		_Layout();
	}

	virtual void
	AttachedToWindow()
	{
		_Layout();
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		SetLowColor(background);
		FillRect(updateRect, B_SOLID_LOW);
		for (size_t i = 0; i < fVisible.size(); i++) {
			BRect frame = _CardFrame(i);
			if (frame.Intersects(updateRect))
				_DrawCard(*fCards[fVisible[i]], frame);
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		for (size_t i = 0; i < fVisible.size(); i++) {
			Card* card = fCards[fVisible[i]];
			if (card->state != kCardIdle && card->state != kCardFailed)
				continue;
			if (!_ButtonFrame(_CardFrame(i)).Contains(where))
				continue;
			BMessage message(kMsgUpdateOne);
			message.AddString("name", card->item.name);
			Window()->PostMessage(&message);
			return;
		}
	}

private:
	void
	_Clear()
	{
		for (size_t i = 0; i < fCards.size(); i++) {
			delete fCards[i]->icon;
			delete fCards[i];
		}
		fCards.clear();
		fVisible.clear();
	}

	int32
	_Columns() const
	{
		return std::max(static_cast<int32>(1),
			static_cast<int32>((Bounds().Width() - 2 * kMargin + kGap) / (kCardMinWidth + kGap)));
	}

	float
	_CardWidth() const
	{
		int32 columns = _Columns();
		return (Bounds().Width() - 2 * kMargin - kGap * (columns - 1)) / columns;
	}

	BRect
	_CardFrame(int32 index) const
	{
		int32 columns = _Columns();
		float width = _CardWidth();
		float left = kMargin + (index % columns) * (width + kGap);
		float top = kMargin + (index / columns) * (kCardHeight + kGap);
		return BRect(left, top, left + width - 1, top + kCardHeight - 1);
	}

	BRect
	_ButtonFrame(BRect card) const
	{
		return BRect(card.left + 12, card.bottom - 32, card.left + 96, card.bottom - 10);
	}

	void
	_Layout()
	{
		fVisible.clear();
		for (size_t i = 0; i < fCards.size(); i++) {
			if (fFilter == kFilterAll || fCards[i]->item.kind == fFilter)
				fVisible.push_back(i);
		}
		int32 columns = _Columns();
		int32 rows = (static_cast<int32>(fVisible.size()) + columns - 1) / columns;
		float content = 2 * kMargin + rows * (kCardHeight + kGap) - kGap;
		BScrollBar* bar = ScrollBar(B_VERTICAL);
		if (bar != NULL) {
			float range = std::max(0.0f, content - Bounds().Height());
			bar->SetRange(0, range);
			bar->SetProportion(content > 0 ? Bounds().Height() / content : 1);
			bar->SetSteps(24, Bounds().Height() - 24);
		}
		Invalidate();
	}

	void
	_DrawCard(const Card& card, BRect frame)
	{
		rgb_color background = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		bool dark = IsDark(background);
		rgb_color dim = tint_color(text, dark ? B_DARKEN_1_TINT : B_LIGHTEN_1_TINT);
		rgb_color surface = Surface(background, 0.05f);

		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		SetHighColor(surface);
		FillRoundRect(frame, kCardRadius, kCardRadius);
		SetHighColor(Surface(background, 0.12f));
		StrokeRoundRect(frame, kCardRadius, kCardRadius);

		BRect tile(frame.left + 12, frame.top + 12, frame.left + 52, frame.top + 52);
		SetHighColor(Surface(surface, 0.08f));
		FillRoundRect(tile, kTileRadius, kTileRadius);
		if (card.icon != NULL)
			DrawBitmap(card.icon, BPoint(tile.left + 4, tile.top + 4));
		else {
			SetHighColor(dim);
			StrokeRoundRect(BRect(tile.left + 10, tile.top + 12, tile.right - 10,
				tile.bottom - 10), 2, 2);
		}

		float textLeft = tile.right + 10;
		float textWidth = frame.right - textLeft - 10;
		BFont bold(be_bold_font);
		SetFont(&bold);
		SetHighColor(text);
		BString name = card.item.name;
		bold.TruncateString(&name, B_TRUNCATE_END, textWidth);
		DrawString(name.String(), BPoint(textLeft, frame.top + 28));

		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);
		SetFont(&small);
		SetHighColor(dim);
		BString version = card.item.oldVersion;
		version << " \xe2\x86\x92 " << card.item.newVersion;
		small.TruncateString(&version, B_TRUNCATE_MIDDLE, textWidth);
		DrawString(version.String(), BPoint(textLeft, frame.top + 46));

		std::vector<BString> lines;
		WrapText(small, card.item.summary, frame.Width() - 24, 2, lines);
		for (size_t i = 0; i < lines.size(); i++)
			DrawString(lines[i].String(), BPoint(frame.left + 12, frame.top + 74 + i * 14));

		BRect button = _ButtonFrame(frame);
		SetFont(be_plain_font);
		font_height height;
		be_plain_font->GetHeight(&height);
		float baseline = button.top + (button.Height() + height.ascent - height.descent) / 2;
		const char* label = "Update";
		rgb_color labelColor = accent;
		bool drawButton = false;
		switch (card.state) {
			case kCardIdle:
				drawButton = true;
				break;
			case kCardFailed:
				label = "Failed, try again";
				labelColor = ui_color(B_FAILURE_COLOR);
				drawButton = true;
				break;
			case kCardQueued:
				label = "Waiting" B_UTF8_ELLIPSIS;
				labelColor = dim;
				break;
			case kCardDownloaded:
				label = "Installing" B_UTF8_ELLIPSIS;
				labelColor = dim;
				break;
			case kCardInstalled:
				label = "Installed";
				labelColor = ui_color(B_SUCCESS_COLOR);
				break;
		}
		if (drawButton) {
			SetHighColor(labelColor);
			float width = be_plain_font->StringWidth(label) + 24;
			BRect shape(button.left, button.top, button.left + std::max(width, button.Width()),
				button.bottom);
			if (card.state == kCardIdle) {
				// the primary button: a faint amber fill and a lighter outline
				SetHighColor(labelColor.red, labelColor.green, labelColor.blue, 36);
				FillRoundRect(shape, kButtonRadius, kButtonRadius);
				SetHighColor(mix_color(labelColor, make_color(255, 255, 255), 70));
			}
			StrokeRoundRect(shape, kButtonRadius, kButtonRadius);
			DrawString(label, BPoint(shape.left + 12, baseline));
		} else {
			SetHighColor(labelColor);
			DrawString(label, BPoint(button.left, baseline));
		}

		if (card.item.needsRestart) {
			SetFont(&small);
			SetHighColor(ui_color(B_FAILURE_COLOR));
			const char* restart = "Restart needed";
			DrawString(restart,
				BPoint(frame.right - 10 - small.StringWidth(restart), button.top + 15));
		}
	}

	std::vector<Card*> fCards;
	std::vector<int32> fVisible;
	int32 fFilter;
};


class UpdatesWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "UpdatesWindow")
	UpdatesWindow()
		:
		BWindow(BRect(120, 90, 880, 690), "Updates", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
		fState(kStateChecking),
		fDownloaded(0),
		fTotal(0),
		fInstalledCount(0)
	{
		SetSizeLimits(520, 4000, 420, 4000);

		fHeader = new HeaderView();
		fChips = new ChipsView();
		fCards = new CardsView();
		fScroll = new BScrollView("scroll", fCards, 0, false, true, B_NO_BORDER);

		fUpdateAll = new BButton("updateAll", "Update all", new BMessage(kMsgUpdateAll));
		fCheckAgain = new BButton("check", "Check again", new BMessage(kMsgCheck));
		fUpdateAll->MakeDefault(true);

		// the buttons stay on the left, as on every Nocturne window
		BGroupView* buttonRow = new BGroupView(B_HORIZONTAL, 8);
		buttonRow->GroupLayout()->SetInsets(14, 0, 14, 6);
		buttonRow->AddChild(fUpdateAll);
		buttonRow->AddChild(fCheckAgain);
		buttonRow->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());

		BGroupLayout* root = new BGroupLayout(B_VERTICAL, 0);
		SetLayout(root);
		root->AddView(fHeader);
		root->AddView(buttonRow);
		root->AddView(fChips);
		root->AddView(fScroll);

		_StartCheck();
	}

	virtual bool
	QuitRequested()
	{
		if (fState == kStateInstalling) {
			BAlert* alert = new BAlert("Updates", "Updates are being installed. Wait until they "
				"are done before closing this window.", "OK");
			alert->Go(NULL);
			return false;
		}
		be_app->PostMessage(B_QUIT_REQUESTED);
		return true;
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgCheck:
				if (fState != kStateInstalling)
					_StartCheck();
				break;

			case kMsgChecked:
				_Checked(message);
				break;

			case kMsgFilter: {
				int32 filter = kFilterAll;
				message->FindInt32("filter", &filter);
				fCards->SetFilter(filter);
				break;
			}

			case kMsgUpdateAll: {
				std::vector<BString> names;
				std::vector<Card*>& cards = fCards->Cards();
				for (size_t i = 0; i < cards.size(); i++) {
					if (cards[i]->state == kCardIdle || cards[i]->state == kCardFailed)
						names.push_back(cards[i]->item.name);
				}
				_StartInstall(names);
				break;
			}

			case kMsgUpdateOne: {
				BString name;
				if (message->FindString("name", &name) == B_OK && fState == kStateReady) {
					std::vector<BString> names(1, name);
					_StartInstall(names);
				}
				break;
			}

			case kMsgLine: {
				BString line;
				if (message->FindString("line", &line) == B_OK)
					_HandleLine(line);
				break;
			}

			case kMsgInstallDone: {
				int32 result = -1;
				message->FindInt32("result", &result);
				_InstallDone(result);
				break;
			}

			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	void
	_StartCheck()
	{
		fState = kStateChecking;
		_UpdateHeader();
		CheckJob* job = new CheckJob;
		job->target = BMessenger(this);
		thread_id thread = spawn_thread(CheckThread, "check", B_LOW_PRIORITY, job);
		if (thread < 0) {
			delete job;
			fState = kStateReady;
			_UpdateHeader();
			return;
		}
		resume_thread(thread);
	}

	void
	_Checked(BMessage* message)
	{
		std::vector<UpdateItem>* items = NULL;
		message->FindPointer("items", reinterpret_cast<void**>(&items));
		int32 status = B_ERROR;
		message->FindInt32("status", &status);
		message->FindString("error", &fError);
		fState = kStateReady;
		if (items == NULL)
			return;

		if (status == B_OK) {
			fCards->SetItems(*items);
			SaveUpdateState(static_cast<int32>(items->size()));
			fCheckedAt = time(NULL);
			fInstalledCount = 0;
		}
		delete items;
		_UpdateChips();
		_UpdateHeader();
	}

	void
	_UpdateChips()
	{
		int32 perKind[kUpdateOther + 1] = {0, 0, 0, 0, 0};
		std::vector<Card*>& cards = fCards->Cards();
		int32 total = 0;
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state == kCardInstalled)
				continue;
			perKind[cards[i]->item.kind]++;
			total++;
		}
		fChips->SetCounts(total, perKind);
		if (fChips->Current() != fCards->Filter())
			fCards->SetFilter(fChips->Current());
	}

	void
	_StartInstall(const std::vector<BString>& names)
	{
		if (names.empty() || fState != kStateReady)
			return;
		BString command("pkgman update -y");
		fInstallNames.clear();
		for (size_t i = 0; i < names.size(); i++) {
			command << " " << names[i];
			fInstallNames.insert(names[i]);
			Card* card = fCards->Find(names[i]);
			if (card != NULL)
				card->state = kCardQueued;
		}
		command << " 2>&1";
		fDownloaded = 0;
		fTotal = static_cast<int32>(names.size());
		fCurrentName = "";
		fState = kStateInstalling;
		_UpdateHeader();
		fCards->Invalidate();

		InstallJob* job = new InstallJob;
		job->target = BMessenger(this);
		job->command = command;
		thread_id thread = spawn_thread(InstallThread, "install", B_NORMAL_PRIORITY, job);
		if (thread < 0) {
			delete job;
			_InstallDone(-1);
			return;
		}
		resume_thread(thread);
	}

	void
	_HandleLine(const BString& line)
	{
		fLastLine = line;
		fLastLine.Trim();
		BString name;
		if (ParseDownloadedPackage(line.String(), name)) {
			Card* card = fCards->Find(name);
			if (card != NULL && card->state != kCardInstalled)
				card->state = kCardDownloaded;
			fDownloaded++;
			fCurrentName = name;
			fCards->Invalidate();
		} else {
			// a package that pkgman adds to the plan, such as one the chosen package needs
			int32 at = fLastLine.FindFirst("upgrade package ");
			if (at >= 0) {
				BString rest;
				fLastLine.CopyInto(rest, at + 16, fLastLine.Length());
				int32 dash = rest.FindFirst('-');
				if (dash > 0) {
					rest.Truncate(dash);
					if (fInstallNames.insert(rest).second) {
						fTotal++;
						Card* card = fCards->Find(rest);
						if (card != NULL)
							card->state = kCardQueued;
					}
				}
			}
		}
		_UpdateHeader();
	}

	void
	_InstallDone(int32 result)
	{
		fState = kStateReady;
		std::vector<Card*>& cards = fCards->Cards();
		bool failed = result != 0;
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state == kCardQueued || cards[i]->state == kCardDownloaded) {
				cards[i]->state = failed ? kCardFailed : kCardInstalled;
				if (!failed)
					fInstalledCount++;
			}
		}
		if (failed)
			fError = fLastLine.Length() > 0 ? fLastLine : BString("pkgman stopped.");
		else
			fError = "";

		int32 remaining = 0;
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state != kCardInstalled)
				remaining++;
		}
		SaveUpdateState(remaining);
		fInstallFailed = failed;
		_UpdateChips();
		fCards->Invalidate();
		_UpdateHeader();
	}

	void
	_UpdateHeader()
	{
		std::vector<Card*>& cards = fCards->Cards();
		int32 waiting = 0;
		int32 restart = 0;
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state == kCardInstalled)
				continue;
			waiting++;
		}
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->item.needsRestart
				&& (cards[i]->state == kCardInstalled || fState == kStateInstalling))
				restart++;
		}

		BString title;
		BString subtitle;
		float progress = -1;
		if (fState == kStateChecking) {
			title = "Checking for updates" B_UTF8_ELLIPSIS;
			subtitle = "Asking the package repositories";
		} else if (fState == kStateInstalling) {
			title = "Installing updates";
			subtitle << "Downloaded " << fDownloaded << " of " << fTotal;
			if (fCurrentName.Length() > 0)
				subtitle << " " B_UTF8_ELLIPSIS " " << fCurrentName;
			progress = fTotal > 0 ? static_cast<float>(fDownloaded) / fTotal : 0;
		} else if (fError.Length() > 0 && (cards.empty() || fInstallFailed)) {
			title = fInstallFailed ? "Some updates did not install"
				: "Could not check for updates";
			subtitle = fError;
		} else if (fInstalledCount > 0 && waiting == 0) {
			title = "Everything is up to date";
			subtitle << fInstalledCount << (fInstalledCount == 1 ? " package" : " packages")
				<< " updated";
			if (restart > 0)
				subtitle << ". Restart to finish the system update.";
		} else if (cards.empty()) {
			title = "Everything is up to date";
			subtitle = _CheckedText();
		} else {
			title << waiting << (waiting == 1 ? " update available" : " updates available");
			subtitle = _CheckedText();
			if (restart > 0)
				subtitle << " " B_UTF8_ELLIPSIS " restart needed after the system update";
		}
		fHeader->SetText(title.String(), subtitle.String(), progress);
		fUpdateAll->SetEnabled(fState == kStateReady && waiting > 0);
		fCheckAgain->SetEnabled(fState != kStateInstalling);
	}

	BString
	_CheckedText() const
	{
		BString text("Checked ");
		if (fCheckedAt == 0)
			return BString("Not checked yet");
		char buffer[32];
		strftime(buffer, sizeof(buffer), "at %H:%M", localtime(&fCheckedAt));
		text << buffer;
		return text;
	}

	HeaderView* fHeader;
	ChipsView* fChips;
	CardsView* fCards;
	BScrollView* fScroll;
	BButton* fUpdateAll;
	BButton* fCheckAgain;
	int32 fState;
	int32 fDownloaded;
	int32 fTotal;
	int32 fInstalledCount;
	bool fInstallFailed = false;
	time_t fCheckedAt = 0;
	BString fError;
	BString fLastLine;
	BString fCurrentName;
	std::set<BString> fInstallNames;
};


class UpdatesApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "UpdatesApp")
	UpdatesApp()
		:
		BApplication(kSignature)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		(new UpdatesWindow())->Show();
	}
};


int
main()
{
	Nocturne::Log::Start("NocturneUpdates");
	try {
		UpdatesApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
