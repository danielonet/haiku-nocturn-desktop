/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Updates: the window behind the update mark in the top bar. It checks what has a newer
// version (see NocturneUpdates.h) and shows one card for each package with a check box, its icon,
// a summary and the version change. The window is wide: the counts on top, the tabs with a search
// box, a row for sorting, the cards, and a bar with what is selected. It installs the chosen
// packages, one or all of them, with "pkgman update -y".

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
#include <CheckBox.h>
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <Invoker.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <ScrollBar.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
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
static const uint32 kMsgSearch = 'upsr';
static const uint32 kMsgSort = 'upso';
static const uint32 kMsgRestartOnly = 'uprn';
static const uint32 kMsgSelection = 'upsl';
static const uint32 kMsgUpdateSelected = 'upus';
static const uint32 kMsgPostpone = 'uppp';
static const uint32 kMsgRestartNow = 'uprs';

static const int32 kFilterAll = -1;

static const float kCardRadius = 8;
static const float kTileRadius = 6;
static const float kButtonRadius = 4;
static const float kMargin = 14;
static const float kHeaderHeight = 108;


// The window frame: as large as the design, but never larger than the screen.
static BRect
WindowFrame()
{
	BRect screen = BScreen().Frame();
	float width = std::min(1040.0f, screen.Width() - 20);
	float height = std::min(700.0f, screen.Height() - 60);
	return BRect(screen.left + 10, screen.top + 30, screen.left + 10 + width - 1,
		screen.top + 30 + height - 1);
}

enum CardState {
	kCardIdle,
	kCardQueued,
	kCardDownloaded,
	kCardInstalled,
	kCardFailed
};

enum SortMode {
	kSortPriority,
	kSortName,
	kSortKind
};

enum WindowState {
	kStateChecking,
	kStateReady,
	kStateInstalling
};


// The names on the tabs.
static const char*
TabName(int32 kind)
{
	switch (kind) {
		case kUpdateApplication:
			return "Applications";
		case kUpdateSystem:
			return "System";
		case kUpdateTool:
			return "Tools";
		case kUpdateLibrary:
			return "Libraries & Dev";
	}
	return "Other";
}


// The label in the corner of a card: the kind of package, nothing for the others.
static const char*
BadgeName(int32 kind)
{
	switch (kind) {
		case kUpdateApplication:
			return "App";
		case kUpdateSystem:
			return "System";
		case kUpdateTool:
			return "Tools";
		case kUpdateLibrary:
			return "Library";
	}
	return "";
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
	bool selected;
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




// The top of the window: the amber mark, what is going on, a bar while installing, and one tile
// for the total and one ring for each kind of package.
class HeaderView : public BView {
public:
	HeaderView(BButton* check)
		:
		BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fCheck(check),
		fProgress(-1),
		fTotal(0)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(700, kHeaderHeight));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kHeaderHeight));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kHeaderHeight));
		for (int32 kind = 0; kind <= kUpdateOther; kind++)
			fPerKind[kind] = 0;
		AddChild(fCheck);
	}

	void
	SetText(const char* title, const char* subtitle, float progress)
	{
		fTitle = title;
		fSubtitle = subtitle;
		fProgress = progress;
		Invalidate();
	}

	void
	SetCounts(int32 total, const int32* perKind)
	{
		fTotal = total;
		for (int32 kind = 0; kind <= kUpdateOther; kind++)
			fPerKind[kind] = perKind[kind];
		Invalidate();
	}

	virtual void
	AttachedToWindow()
	{
		fCheck->ResizeToPreferred();
		fCheck->MoveTo(kMargin + 62, 68);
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

		// the mark: an amber rounded square with an arrow going down into a tray
		BRect tile(kMargin, kMargin, kMargin + 48, kMargin + 48);
		SetHighColor(accent);
		FillRoundRect(tile, 10, 10);
		SetHighColor(make_color(40, 30, 10));
		float centerX = (tile.left + tile.right) / 2;
		FillRect(BRect(centerX - 3, tile.top + 9, centerX + 3, tile.top + 24));
		FillTriangle(BPoint(centerX - 11, tile.top + 22), BPoint(centerX + 11, tile.top + 22),
			BPoint(centerX, tile.top + 34));
		FillRect(BRect(centerX - 12, tile.top + 37, centerX + 12, tile.top + 39));

		BFont font(be_bold_font);
		font.SetSize(be_plain_font->Size() * 1.7f);
		SetFont(&font);
		SetHighColor(text);
		DrawString(fTitle.String(), BPoint(kMargin + 62, kMargin + 22));

		SetFont(be_plain_font);
		SetHighColor(dim);
		DrawString(fSubtitle.String(), BPoint(kMargin + 62, kMargin + 42));

		_DrawTiles(background, text, accent, dim);

		if (fProgress >= 0) {
			// the bar of the design: a dark rounded track with an amber fill
			BRect track(kMargin, Bounds().bottom - 9, Bounds().right - kMargin,
				Bounds().bottom - 3);
			SetHighColor(text.red, text.green, text.blue, 14);
			FillRoundRect(track, 3, 3);
			float width = std::max(track.Height(), track.Width() * std::min(fProgress, 1.0f));
			SetHighColor(accent);
			FillRoundRect(BRect(track.left, track.top, track.left + width, track.bottom), 3, 3);
		}
	}

private:
	void
	_DrawTiles(rgb_color background, rgb_color text, rgb_color accent, rgb_color dim)
	{
		const float tileWidth = 74;
		const float tileHeight = 80;
		const float gap = 8;
		float left = Bounds().right - kMargin - 6 * tileWidth - 5 * gap;
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);
		BFont big(be_bold_font);
		big.SetSize(be_plain_font->Size() * 1.5f);

		const char* const labels[6] = {"Total", "Apps", "System", "Tools", "Libraries", "Other"};
		const int32 kinds[6] = {-1, kUpdateApplication, kUpdateSystem, kUpdateTool,
			kUpdateLibrary, kUpdateOther};
		for (int32 i = 0; i < 6; i++) {
			BRect frame(left, kMargin, left + tileWidth, kMargin + tileHeight);
			left += tileWidth + gap;
			SetHighColor(Surface(background, 0.05f));
			FillRoundRect(frame, kCardRadius, kCardRadius);
			SetHighColor(Surface(background, 0.12f));
			StrokeRoundRect(frame, kCardRadius, kCardRadius);

			int32 count = kinds[i] < 0 ? fTotal : fPerKind[kinds[i]];
			BString number;
			number << count;
			BPoint center((frame.left + frame.right) / 2, frame.top + 30);
			if (kinds[i] >= 0) {
				// a ring that shows the share of the whole
				SetPenSize(3);
				SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
				SetHighColor(text.red, text.green, text.blue, 24);
				StrokeEllipse(center, 19, 19);
				if (count > 0 && fTotal > 0) {
					SetHighColor(accent);
					if (count >= fTotal)
						StrokeEllipse(center, 19, 19);
					else
						StrokeArc(center, 19, 19, 90, -360.0f * count / fTotal);
				}
				SetPenSize(1);
			}
			SetFont(&big);
			SetHighColor(kinds[i] < 0 ? accent : text);
			DrawString(number.String(), BPoint(center.x - big.StringWidth(number.String()) / 2,
				center.y + 6));
			SetFont(&small);
			SetHighColor(dim);
			DrawString(labels[i], BPoint(center.x - small.StringWidth(labels[i]) / 2,
				frame.bottom - 9));
		}
	}

	BButton* fCheck;
	BString fTitle;
	BString fSubtitle;
	float fProgress;
	int32 fTotal;
	int32 fPerKind[kUpdateOther + 1];
};


// The row of tabs: All Updates, System, Applications and so on, each with its count.
class ChipsView : public BView {
public:
	ChipsView()
		:
		BView("chips", B_WILL_DRAW),
		fCurrent(kFilterAll)
	{
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		SetExplicitMinSize(BSize(420, 34));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 34));
		SetExplicitPreferredSize(BSize(B_SIZE_UNSET, 34));
		SetCounts(0, NULL);
	}

	void
	SetCounts(int32 total, const int32* perKind)
	{
		// the order of the design, which is not the order of the kinds
		const int32 order[kUpdateOther + 1] = {kUpdateSystem, kUpdateApplication, kUpdateTool,
			kUpdateLibrary, kUpdateOther};
		fChips.clear();
		Chip all = {kFilterAll, BString("All Updates (") << total << ")", BRect()};
		fChips.push_back(all);
		for (int32 i = 0; i <= kUpdateOther; i++) {
			Chip chip = {order[i], BString(TabName(order[i])) << " ("
				<< (perKind != NULL ? perKind[order[i]] : 0) << ")", BRect()};
			fChips.push_back(chip);
		}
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
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		SetLowColor(background);
		FillRect(Bounds(), B_SOLID_LOW);
		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);

		font_height height;
		be_plain_font->GetHeight(&height);

		float x = kMargin;
		for (size_t i = 0; i < fChips.size(); i++) {
			float width = be_plain_font->StringWidth(fChips[i].label.String()) + 26;
			fChips[i].frame = BRect(x, 3, x + width, 29);
			x += width + 6;

			BRect frame = fChips[i].frame;
			bool active = fChips[i].filter == fCurrent;
			SetHighColor(active ? Surface(background, 0.16f) : Surface(background, 0.05f));
			FillRoundRect(frame, kButtonRadius + 2, kButtonRadius + 2);
			SetHighColor(active ? mix_color(background, accent, 150) : Surface(background, 0.12f));
			StrokeRoundRect(frame, kButtonRadius + 2, kButtonRadius + 2);
			SetHighColor(text);
			DrawString(fChips[i].label.String(),
				BPoint(frame.left + 13, 16 + (height.ascent - height.descent) / 2));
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


static const float kGap = 10;
static const float kCardMinWidth = 300;
static const float kCardHeight = 150;


// The order of the cards: the ones that need a restart and the system first, or by name or kind.
struct CardOrder {
	CardOrder(const std::vector<Card*>& cards, int32 sort)
		:
		fCards(cards),
		fSort(sort)
	{
	}

	bool
	operator()(int32 first, int32 second) const
	{
		const UpdateItem& a = fCards[first]->item;
		const UpdateItem& b = fCards[second]->item;
		if (fSort == kSortPriority) {
			if (a.needsRestart != b.needsRestart)
				return a.needsRestart;
			if (a.kind != b.kind)
				return Rank(a.kind) < Rank(b.kind);
		} else if (fSort == kSortKind && a.kind != b.kind)
			return Rank(a.kind) < Rank(b.kind);
		return a.name < b.name;
	}

private:
	static int32
	Rank(int32 kind)
	{
		switch (kind) {
			case kUpdateSystem:
				return 0;
			case kUpdateApplication:
				return 1;
			case kUpdateTool:
				return 2;
			case kUpdateLibrary:
				return 3;
		}
		return 4;
	}

	const std::vector<Card*>& fCards;
	int32 fSort;
};


// The cards, laid out in as many columns as fit.
class CardsView : public BView {
public:
	CardsView()
		:
		BView("cards", B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
		fFilter(kFilterAll),
		fSort(kSortPriority),
		fRestartOnly(false)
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
			card->selected = true;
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

	void
	SetSearch(const char* search)
	{
		fSearch = search;
		ScrollTo(0, 0);
		_Layout();
	}

	void
	SetSort(int32 sort)
	{
		fSort = sort;
		_Layout();
	}

	void
	SetRestartOnly(bool only)
	{
		fRestartOnly = only;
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
			BRect frame = _CardFrame(i);
			if (_BoxFrame(frame).InsetByCopy(-4, -4).Contains(where)) {
				card->selected = !card->selected;
				Invalidate(frame);
				Window()->PostMessage(kMsgSelection);
				return;
			}
			if (_ButtonFrame(frame).Contains(where)) {
				BMessage message(kMsgUpdateOne);
				message.AddString("name", card->item.name);
				Window()->PostMessage(&message);
				return;
			}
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
	_BoxFrame(BRect card) const
	{
		return BRect(card.left + 12, card.top + 20, card.left + 28, card.top + 36);
	}

	BRect
	_ButtonFrame(BRect card) const
	{
		return BRect(card.right - 12 - 92, card.bottom - 32, card.right - 12, card.bottom - 10);
	}

	bool
	_Matches(const Card& card) const
	{
		if (fFilter != kFilterAll && card.item.kind != fFilter)
			return false;
		if (fRestartOnly && !card.item.needsRestart)
			return false;
		if (fSearch.Length() == 0)
			return true;
		return card.item.name.IFindFirst(fSearch) >= 0
			|| card.item.summary.IFindFirst(fSearch) >= 0;
	}

	void
	_Layout()
	{
		fVisible.clear();
		for (size_t i = 0; i < fCards.size(); i++) {
			if (_Matches(*fCards[i]))
				fVisible.push_back(i);
		}
		std::stable_sort(fVisible.begin(), fVisible.end(), CardOrder(fCards, fSort));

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

	// A small rounded label whose right edge is at right; returns its left edge.
	float
	_DrawPill(float right, float top, const char* label, rgb_color color, const BFont& font)
	{
		float width = font.StringWidth(label) + 16;
		BRect pill(right - width, top, right, top + 18);
		SetFont(&font);
		SetHighColor(color.red, color.green, color.blue, 40);
		FillRoundRect(pill, 9, 9);
		SetHighColor(color.red, color.green, color.blue, 110);
		StrokeRoundRect(pill, 9, 9);
		SetHighColor(color);
		font_height height;
		font.GetHeight(&height);
		DrawString(label, BPoint(pill.left + 8, top + 9 + (height.ascent - height.descent) / 2));
		return pill.left;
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
		bool open = card.state == kCardIdle || card.state == kCardFailed;

		SetDrawingMode(B_OP_ALPHA);
		SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
		SetHighColor(surface);
		FillRoundRect(frame, kCardRadius, kCardRadius);
		SetHighColor(Surface(background, 0.12f));
		StrokeRoundRect(frame, kCardRadius, kCardRadius);

		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.9f);

		if (open) {
			BRect box = _BoxFrame(frame);
			if (card.selected) {
				SetHighColor(accent);
				FillRoundRect(box, 3, 3);
				SetHighColor(make_color(40, 30, 10));
				SetPenSize(2);
				StrokeLine(BPoint(box.left + 4, box.top + 8), BPoint(box.left + 7, box.top + 11));
				StrokeLine(BPoint(box.left + 7, box.top + 11), BPoint(box.right - 3, box.top + 4));
				SetPenSize(1);
			} else {
				SetHighColor(dim);
				StrokeRoundRect(box, 3, 3);
			}
		}

		BRect tile(frame.left + 38, frame.top + 12, frame.left + 82, frame.top + 56);
		SetHighColor(Surface(surface, 0.08f));
		FillRoundRect(tile, kTileRadius, kTileRadius);
		if (card.icon != NULL)
			DrawBitmap(card.icon, BPoint(tile.left + 6, tile.top + 6));
		else {
			SetHighColor(dim);
			StrokeRoundRect(BRect(tile.left + 10, tile.top + 12, tile.right - 10,
				tile.bottom - 10), 2, 2);
		}

		// the label in the corner: a restart warning, or the kind of package
		float badgeLeft = frame.right - 12;
		if (card.item.needsRestart) {
			badgeLeft = _DrawPill(frame.right - 12, frame.top + 12, "Restart needed",
				ui_color(B_FAILURE_COLOR), small);
		} else if (strlen(BadgeName(card.item.kind)) > 0) {
			badgeLeft = _DrawPill(frame.right - 12, frame.top + 12, BadgeName(card.item.kind),
				dim, small);
		}

		float textLeft = tile.right + 10;
		float textWidth = badgeLeft - textLeft - 8;
		BFont bold(be_bold_font);
		SetFont(&bold);
		SetHighColor(text);
		BString name = card.item.name;
		bold.TruncateString(&name, B_TRUNCATE_END, textWidth);
		DrawString(name.String(), BPoint(textLeft, frame.top + 30));

		SetFont(&small);
		SetHighColor(dim);
		BString repository = card.item.repository;
		small.TruncateString(&repository, B_TRUNCATE_END, textWidth);
		DrawString(repository.String(), BPoint(textLeft, frame.top + 48));

		// the version change in a pill of its own
		BRect version(frame.left + 12, frame.top + 64, frame.right - 12, frame.top + 84);
		SetHighColor(Surface(surface, 0.08f));
		FillRoundRect(version, 10, 10);
		BString versions = card.item.oldVersion;
		versions << " \xe2\x86\x92 " << card.item.newVersion;
		small.TruncateString(&versions, B_TRUNCATE_MIDDLE, version.Width() - 20);
		SetHighColor(text);
		DrawString(versions.String(), BPoint(version.left + 10, version.top + 14));

		SetHighColor(dim);
		std::vector<BString> lines;
		WrapText(small, card.item.summary, frame.Width() - 24, 2, lines);
		for (size_t i = 0; i < lines.size(); i++)
			DrawString(lines[i].String(), BPoint(frame.left + 12, frame.top + 102 + i * 14));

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
				label = "Retry";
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
		float labelWidth = be_plain_font->StringWidth(label);
		if (drawButton) {
			// the primary button: a faint amber fill and an amber outline
			SetHighColor(labelColor.red, labelColor.green, labelColor.blue, 30);
			FillRoundRect(button, kButtonRadius, kButtonRadius);
			SetHighColor(labelColor);
			StrokeRoundRect(button, kButtonRadius, kButtonRadius);
			DrawString(label, BPoint(button.left + (button.Width() - labelWidth) / 2, baseline));
		} else {
			SetHighColor(labelColor);
			DrawString(label, BPoint(button.right - labelWidth, baseline));
		}
	}

	std::vector<Card*> fCards;
	std::vector<int32> fVisible;
	int32 fFilter;
	int32 fSort;
	bool fRestartOnly;
	BString fSearch;
};


class UpdatesWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "UpdatesWindow")
	UpdatesWindow()
		:
		BWindow(WindowFrame(), "Updates", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
		fState(kStateChecking),
		fDownloaded(0),
		fTotal(0),
		fInstalledCount(0)
	{
		SetSizeLimits(860, 4000, 520, 4000);

		fCheckAgain = new BButton("check", "Check for updates", new BMessage(kMsgCheck));
		fHeader = new HeaderView(fCheckAgain);
		fChips = new ChipsView();
		fCards = new CardsView();
		fScroll = new BScrollView("scroll", fCards, 0, false, true, B_NO_BORDER);

		fSearch = new BTextControl("search", "Search:", "", NULL);
		fSearch->SetModificationMessage(new BMessage(kMsgSearch));
		fSearch->SetExplicitMaxSize(BSize(260, B_SIZE_UNSET));

		BGroupView* tabRow = new BGroupView(B_HORIZONTAL, 8);
		tabRow->GroupLayout()->SetInsets(0, 0, kMargin, 0);
		tabRow->AddChild(fChips);
		tabRow->AddChild(fSearch);

		fUpdateAll = new BButton("updateAll", "Update All", new BMessage(kMsgUpdateAll));

		BPopUpMenu* sortMenu = new BPopUpMenu("sort");
		const char* const sortNames[] = {"Priority", "Name", "Kind"};
		for (int32 i = 0; i < 3; i++) {
			BMessage* message = new BMessage(kMsgSort);
			message->AddInt32("sort", i);
			BMenuItem* item = new BMenuItem(sortNames[i], message);
			sortMenu->AddItem(item);
			if (i == kSortPriority)
				item->SetMarked(true);
		}
		BMenuField* sortField = new BMenuField("sortField", "Sort:", sortMenu);
		fRestartOnly = new BCheckBox("restartOnly", "Show restart required only",
			new BMessage(kMsgRestartOnly));

		// the buttons stay on the left, as on every Nocturne window
		BGroupView* toolbar = new BGroupView(B_HORIZONTAL, 8);
		toolbar->GroupLayout()->SetInsets(kMargin, 4, kMargin, 8);
		toolbar->AddChild(fUpdateAll);
		toolbar->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		toolbar->AddChild(sortField);
		toolbar->AddChild(fRestartOnly);

		fSelectedText = new BStringView("selected", "");
		fUpdateSelected = new BButton("updateSelected", "Update All Selected",
			new BMessage(kMsgUpdateSelected));
		fUpdateSelected->MakeDefault(true);
		fPostpone = new BButton("postpone", "Cancel / Postpone", new BMessage(kMsgPostpone));
		fAutoRestart = new BCheckBox("autoRestart", "Automatically restart when finished",
			NULL);

		BGroupView* footer = new BGroupView(B_HORIZONTAL, 12);
		footer->GroupLayout()->SetInsets(kMargin, 10, kMargin, 10);
		footer->AddChild(fSelectedText);
		footer->AddChild(fUpdateSelected);
		footer->AddChild(fPostpone);
		footer->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		footer->AddChild(fAutoRestart);

		BGroupLayout* root = new BGroupLayout(B_VERTICAL, 0);
		SetLayout(root);
		root->AddView(fHeader);
		root->AddView(new BSeparatorView(B_HORIZONTAL));
		root->AddView(tabRow);
		root->AddView(toolbar);
		root->AddView(fScroll);
		root->AddView(new BSeparatorView(B_HORIZONTAL));
		root->AddView(footer);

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

			case kMsgSearch:
				fCards->SetSearch(fSearch->Text());
				break;

			case kMsgSort: {
				int32 sort = kSortPriority;
				message->FindInt32("sort", &sort);
				fCards->SetSort(sort);
				break;
			}

			case kMsgRestartOnly:
				fCards->SetRestartOnly(fRestartOnly->Value() == B_CONTROL_ON);
				break;

			case kMsgSelection:
				_UpdateFooter();
				break;

			case kMsgPostpone:
				PostMessage(B_QUIT_REQUESTED);
				break;

			case kMsgUpdateAll:
				_StartInstall(_Names(false));
				break;

			case kMsgUpdateSelected:
				_StartInstall(_Names(true));
				break;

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

			case kMsgRestartNow: {
				int32 which = 0;
				if (message->FindInt32("which", &which) == B_OK && which == 1) {
					Nocturne::Log::Info("restarting after the updates");
					system("shutdown -r");
				}
				break;
			}

			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	// The packages that can be installed: the ticked ones, or all of them.
	std::vector<BString>
	_Names(bool selectedOnly)
	{
		std::vector<BString> names;
		std::vector<Card*>& cards = fCards->Cards();
		for (size_t i = 0; i < cards.size(); i++) {
			bool open = cards[i]->state == kCardIdle || cards[i]->state == kCardFailed;
			if (open && (!selectedOnly || cards[i]->selected))
				names.push_back(cards[i]->item.name);
		}
		return names;
	}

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
		_UpdateHeader();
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
		bool restart = false;
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state == kCardQueued || cards[i]->state == kCardDownloaded) {
				cards[i]->state = failed ? kCardFailed : kCardInstalled;
				if (!failed) {
					fInstalledCount++;
					cards[i]->selected = false;
					restart = restart || cards[i]->item.needsRestart;
				}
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
		fCards->Invalidate();
		_UpdateHeader();

		if (!failed && restart && fAutoRestart->Value() == B_CONTROL_ON) {
			// the person asked for it, but a restart closes everything: ask once more
			BAlert* alert = new BAlert("Updates", "The updates are installed. Restart the "
				"computer now to finish them?", "Later", "Restart");
			alert->Go(new BInvoker(new BMessage(kMsgRestartNow), BMessenger(this)));
		}
	}

	void
	_UpdateFooter()
	{
		std::vector<Card*>& cards = fCards->Cards();
		int32 selected = 0;
		for (size_t i = 0; i < cards.size(); i++) {
			bool open = cards[i]->state == kCardIdle || cards[i]->state == kCardFailed;
			if (open && cards[i]->selected)
				selected++;
		}
		BString text;
		text << selected << (selected == 1 ? " update selected" : " updates selected");
		fSelectedText->SetText(text.String());

		BString label("Update All Selected");
		if (selected > 0)
			label << " (" << selected << ")";
		fUpdateSelected->SetLabel(label.String());
		fUpdateSelected->SetEnabled(fState == kStateReady && selected > 0);
		fPostpone->SetEnabled(fState != kStateInstalling);
	}

	void
	_UpdateHeader()
	{
		std::vector<Card*>& cards = fCards->Cards();
		int32 waiting = 0;
		int32 restart = 0;
		int32 open = 0;
		int32 perKind[kUpdateOther + 1] = {0, 0, 0, 0, 0};
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->state == kCardInstalled)
				continue;
			waiting++;
			perKind[cards[i]->item.kind]++;
			if (cards[i]->state == kCardIdle || cards[i]->state == kCardFailed)
				open++;
		}
		for (size_t i = 0; i < cards.size(); i++) {
			if (cards[i]->item.needsRestart
				&& (cards[i]->state == kCardInstalled || fState == kStateInstalling))
				restart++;
		}
		fHeader->SetCounts(waiting, perKind);
		fChips->SetCounts(waiting, perKind);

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

		BString all("Update All");
		if (open > 0)
			all << " (" << open << ")";
		fUpdateAll->SetLabel(all.String());
		fUpdateAll->SetEnabled(fState == kStateReady && open > 0);
		fCheckAgain->SetEnabled(fState != kStateInstalling);
		_UpdateFooter();
	}

	BString
	_CheckedText() const
	{
		if (fCheckedAt == 0)
			return BString("Not checked yet");
		char buffer[32];
		strftime(buffer, sizeof(buffer), "%H:%M", localtime(&fCheckedAt));
		BString text("Last checked: Today at ");
		text << buffer;
		return text;
	}

	HeaderView* fHeader;
	ChipsView* fChips;
	CardsView* fCards;
	BScrollView* fScroll;
	BTextControl* fSearch;
	BButton* fUpdateAll;
	BButton* fCheckAgain;
	BCheckBox* fRestartOnly;
	BStringView* fSelectedText;
	BButton* fUpdateSelected;
	BButton* fPostpone;
	BCheckBox* fAutoRestart;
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
