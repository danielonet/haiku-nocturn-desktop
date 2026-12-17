/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Vitals: a resource monitor in the style of GNOME Resources. A sidebar shows a live
// mini graph for each resource; the page for the chosen one is on the right.
// Pages: Processor, Memory, Network, File systems, Processes.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <net/if.h>

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <CardLayout.h>
#include <Directory.h>
#include <Entry.h>
#include <Font.h>
#include <fs_info.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <ListItem.h>
#include <ListView.h>
#include <Messenger.h>
#include <MessageRunner.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <View.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "NocturneLog.h"


static const char* kSignature = "application/x-vnd.Nocturne-Vitals";
static const int32 kHistoryLength = 60;
static const bigtime_t kInterval = 1000000;

static const uint32 kMsgTick = 'tick';
static const uint32 kMsgPage = 'page';
static const uint32 kMsgSearch = 'srch';
static const uint32 kMsgQuitTeam = 'qtem';
static const uint32 kMsgKillTeam = 'ktem';
static const uint32 kMsgSort = 'sort';

static const rgb_color kProcessorColor = {53, 132, 228, 255};
static const rgb_color kMemoryColor = {200, 70, 150, 255};
static const rgb_color kNetworkColor = {38, 162, 150, 255};
static const rgb_color kSendColor = {120, 214, 200, 255};
static const rgb_color kDiskColor = {230, 140, 40, 255};


static BString
FormatBytes(double bytes)
{
	static const char* const kUnits[] = {"B", "KiB", "MiB", "GiB", "TiB"};
	int32 unit = 0;
	while (bytes >= 1024 && unit < 4) {
		bytes /= 1024;
		unit++;
	}
	BString text;
	char buffer[32];
	snprintf(buffer, sizeof(buffer), unit == 0 ? "%.0f %s" : "%.1f %s", bytes, kUnits[unit]);
	text = buffer;
	return text;
}


static BString
FormatPercent(float percent)
{
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%.0f %%", percent);
	return BString(buffer);
}


static BString
FormatDuration(bigtime_t time)
{
	int64 minutes = time / 60000000;
	int64 hours = minutes / 60;
	int64 days = hours / 24;
	BString text;
	if (days > 0)
		text << days << " d ";
	if (hours > 0)
		text << (hours % 24) << " h ";
	text << (minutes % 60) << " min";
	return text;
}


class History {
public:
	History()
	{
	}

	void
	Add(float value)
	{
		fValues.push_back(value);
		if (static_cast<int32>(fValues.size()) > kHistoryLength)
			fValues.erase(fValues.begin());
	}

	int32
	Count() const
	{
		return static_cast<int32>(fValues.size());
	}

	float
	At(int32 index) const
	{
		return fValues[index];
	}

	float
	Last() const
	{
		return fValues.empty() ? 0 : fValues.back();
	}

	float
	Maximum() const
	{
		float maximum = 0;
		for (size_t i = 0; i < fValues.size(); i++)
			maximum = std::max(maximum, fValues[i]);
		return maximum;
	}

private:
	std::vector<float> fValues;
};


// Draws one history as a filled line graph, newest sample at the right edge.
static void
DrawSeries(BView* view, BRect rect, const History& history, rgb_color color, float maximum)
{
	int32 count = history.Count();
	if (count < 2 || maximum <= 0)
		return;
	float step = rect.Width() / (kHistoryLength - 1);
	float left = rect.right - step * (count - 1);
	BPoint points[kHistoryLength + 2];
	int32 used = 0;
	points[used++] = BPoint(left, rect.bottom);
	for (int32 i = 0; i < count; i++) {
		float value = std::min(history.At(i) / maximum, 1.0f);
		points[used++] = BPoint(left + step * i, rect.bottom - value * rect.Height());
	}
	points[used++] = BPoint(rect.right, rect.bottom);

	view->SetDrawingMode(B_OP_ALPHA);
	view->SetHighColor(color.red, color.green, color.blue, 70);
	view->FillPolygon(points, used);
	view->SetHighColor(color);
	view->SetPenSize(1.5);
	view->StrokePolygon(points + 1, used - 2, false);
	view->SetPenSize(1);
	view->SetDrawingMode(B_OP_COPY);
}


static rgb_color
CardColor()
{
	// a little lighter than the window; tint_color() jumps too far on a dark window
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	float amount = panel.IsLight() ? 0.6f : 0.06f;
	rgb_color card;
	card.red = static_cast<uint8>(panel.red + (255 - panel.red) * amount);
	card.green = static_cast<uint8>(panel.green + (255 - panel.green) * amount);
	card.blue = static_cast<uint8>(panel.blue + (255 - panel.blue) * amount);
	card.alpha = 255;
	return card;
}


class GraphView : public BView {
public:
	GraphView(const char* name, rgb_color color, const History* primary,
		const History* secondary = NULL, float fixedMaximum = 0)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fColor(color),
		fPrimary(primary),
		fSecondary(secondary),
		fMaximum(fixedMaximum)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(120, 90));
	}

	void
	SetCaption(const BString& caption)
	{
		fCaption = caption;
	}

	void
	SetSecondaryColor(rgb_color color)
	{
		fSecondaryColor = color;
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(bounds);
		BRect card = bounds.InsetByCopy(1, 1);
		SetHighColor(CardColor());
		FillRoundRect(card, 8, 8);
		SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
		StrokeRoundRect(card, 8, 8);

		BRect plot = card.InsetByCopy(10, 10);
		plot.top += 18;
		SetHighColor(tint_color(CardColor(), B_DARKEN_1_TINT));
		for (int32 i = 1; i < 4; i++) {
			float y = plot.top + plot.Height() * i / 4;
			StrokeLine(BPoint(plot.left, y), BPoint(plot.right, y));
		}
		float maximum = fMaximum;
		if (maximum <= 0) {
			maximum = fPrimary->Maximum();
			if (fSecondary != NULL)
				maximum = std::max(maximum, fSecondary->Maximum());
			maximum = std::max(maximum * 1.2f, 4096.0f);
		}
		DrawSeries(this, plot, *fPrimary, fColor, maximum);
		if (fSecondary != NULL)
			DrawSeries(this, plot, *fSecondary, fSecondaryColor, maximum);

		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		SetFont(be_plain_font);
		font_height height;
		be_plain_font->GetHeight(&height);
		DrawString(fCaption.String(), BPoint(card.left + 10, card.top + 8 + height.ascent));
	}

private:
	rgb_color fColor;
	rgb_color fSecondaryColor;
	const History* fPrimary;
	const History* fSecondary;
	float fMaximum;
	BString fCaption;
};


// Lines of "label  value", drawn in two columns of cards' text.
class StatsView : public BView {
public:
	StatsView(const char* name)
		:
		BView(name, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(120, 70));
	}

	void
	Clear()
	{
		fLabels.clear();
		fValues.clear();
	}

	void
	Add(const char* label, const BString& value)
	{
		fLabels.push_back(BString(label));
		fValues.push_back(value);
	}

	virtual void
	Draw(BRect)
	{
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(Bounds());
		font_height height;
		be_plain_font->GetHeight(&height);
		float lineHeight = height.ascent + height.descent + 8;
		float columnWidth = Bounds().Width() / 2;
		int32 perColumn = std::max<int32>(1, static_cast<int32>(Bounds().Height() / lineHeight));
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
		for (size_t i = 0; i < fLabels.size(); i++) {
			float x = (i / perColumn) * columnWidth + 4;
			float y = (i % perColumn) * lineHeight + height.ascent + 4;
			SetHighColor(dim);
			DrawString(fLabels[i].String(), BPoint(x, y));
			SetHighColor(text);
			DrawString(fValues[i].String(), BPoint(x + 130, y));
		}
	}

private:
	std::vector<BString> fLabels;
	std::vector<BString> fValues;
};


class SidebarItem : public BListItem {
public:
	SidebarItem(const char* title, rgb_color color, const History* history, float maximum)
		:
		BListItem(),
		fTitle(title),
		fColor(color),
		fHistory(history),
		fMaximum(maximum)
	{
	}

	void
	SetValue(const BString& value)
	{
		fValue = value;
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(fHistory != NULL ? 66 : 34);
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool)
	{
		rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
			: ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
			: ui_color(B_LIST_ITEM_TEXT_COLOR);
		owner->SetHighColor(background);
		owner->FillRect(frame);
		font_height height;
		be_plain_font->GetHeight(&height);
		owner->SetHighColor(text);
		owner->SetFont(be_bold_font);
		owner->DrawString(fTitle.String(), BPoint(frame.left + 12, frame.top + 6 + height.ascent));
		owner->SetFont(be_plain_font);
		if (fValue.Length() > 0) {
			owner->DrawString(fValue.String(), BPoint(frame.right - 12
				- owner->StringWidth(fValue.String()), frame.top + 6 + height.ascent));
		}
		if (fHistory != NULL) {
			BRect graph(frame.left + 12, frame.top + 28, frame.right - 12, frame.bottom - 8);
			owner->SetHighColor(tint_color(background, B_DARKEN_1_TINT));
			owner->FillRoundRect(graph, 4, 4);
			float maximum = fMaximum;
			if (maximum <= 0)
				maximum = std::max(fHistory->Maximum() * 1.2f, 4096.0f);
			owner->ClipToRect(graph);
			DrawSeries(owner, graph, *fHistory, fColor, maximum);
			owner->ConstrainClippingRegion(NULL);
		}
	}

private:
	BString fTitle;
	BString fValue;
	rgb_color fColor;
	const History* fHistory;
	float fMaximum;
};


struct ProcessRow {
	team_id team;
	BString name;
	float cpu;
	int64 memory;
	int32 threads;
	bigtime_t lastTime;
	bool seen;
};


enum {
	kSortName,
	kSortId,
	kSortCpu,
	kSortMemory,
	kSortThreads
};

static int32 sSortColumn = kSortCpu;
static bool sSortDescending = true;


class ProcessItem : public BListItem {
public:
	ProcessItem(team_id team)
		:
		BListItem()
	{
		fRow.team = team;
		fRow.cpu = 0;
		fRow.memory = 0;
		fRow.threads = 0;
		fRow.lastTime = 0;
		fRow.seen = true;
	}

	ProcessRow&
	Row()
	{
		return fRow;
	}

	// right edges of the numeric columns, counted from the right edge of the list
	static void
	ColumnEdges(float width, float edges[4])
	{
		edges[3] = width - 16;	// threads
		edges[2] = width - 90;	// memory
		edges[1] = width - 170;	// cpu
		edges[0] = width - 240;	// id
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool)
	{
		rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
			: ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
			: ui_color(B_LIST_ITEM_TEXT_COLOR);
		owner->SetHighColor(background);
		owner->FillRect(frame);
		owner->SetHighColor(text);
		owner->SetFont(be_plain_font);
		font_height height;
		be_plain_font->GetHeight(&height);
		float baseline = frame.top + (frame.Height() + height.ascent - height.descent) / 2;

		float edges[4];
		ColumnEdges(frame.Width(), edges);
		BString name = fRow.name;
		owner->TruncateString(&name, B_TRUNCATE_END, edges[0] - 60);
		owner->DrawString(name.String(), BPoint(frame.left + 12, baseline));
		_Right(owner, BString() << fRow.team, edges[0], baseline);
		_Right(owner, FormatPercent(fRow.cpu), edges[1], baseline);
		_Right(owner, FormatBytes(fRow.memory), edges[2], baseline);
		_Right(owner, BString() << fRow.threads, edges[3], baseline);
	}

private:
	void
	_Right(BView* owner, const BString& text, float edge, float baseline)
	{
		owner->DrawString(text.String(), BPoint(edge - owner->StringWidth(text.String()), baseline));
	}

	ProcessRow fRow;
};


class ProcessHeader : public BView {
public:
	ProcessHeader()
		:
		BView("header", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(100, 26));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 26));
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		SetHighColor(CardColor());
		FillRect(bounds);
		SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
		StrokeLine(bounds.LeftBottom(), bounds.RightBottom());
		SetHighColor(ui_color(B_PANEL_TEXT_COLOR));
		SetFont(be_bold_font);
		font_height height;
		be_bold_font->GetHeight(&height);
		float baseline = (bounds.Height() + height.ascent - height.descent) / 2;
		// the list has a scroll bar next to it, so the columns are measured without it
		float edges[4];
		ProcessItem::ColumnEdges(bounds.Width() - B_V_SCROLL_BAR_WIDTH, edges);
		DrawString(_Label("Process", kSortName), BPoint(12, baseline));
		_Right(_Label("ID", kSortId), edges[0], baseline);
		_Right(_Label("CPU", kSortCpu), edges[1], baseline);
		_Right(_Label("Memory", kSortMemory), edges[2], baseline);
		_Right(_Label("Threads", kSortThreads), edges[3], baseline);
	}

	virtual void
	MouseDown(BPoint where)
	{
		float edges[4];
		ProcessItem::ColumnEdges(Bounds().Width() - B_V_SCROLL_BAR_WIDTH, edges);
		int32 column = kSortName;
		if (where.x > edges[0] - 50)
			column = kSortId;
		if (where.x > edges[1] - 60)
			column = kSortCpu;
		if (where.x > edges[2] - 70)
			column = kSortMemory;
		if (where.x > edges[3] - 70)
			column = kSortThreads;
		if (column == sSortColumn)
			sSortDescending = !sSortDescending;
		else {
			sSortColumn = column;
			sSortDescending = column != kSortName;
		}
		Invalidate();
		Window()->PostMessage(kMsgSort);
	}

private:
	const char*
	_Label(const char* name, int32 column)
	{
		fLabel = name;
		if (column == sSortColumn)
			fLabel << (sSortDescending ? " \xE2\x96\xBE" : " \xE2\x96\xB4");
		return fLabel.String();
	}

	void
	_Right(const char* text, float edge, float baseline)
	{
		DrawString(text, BPoint(edge - StringWidth(text), baseline));
	}

	BString fLabel;
};


static int
CompareProcesses(const void* first, const void* second)
{
	const ProcessRow& a = (*static_cast<ProcessItem* const*>(first))->Row();
	const ProcessRow& b = (*static_cast<ProcessItem* const*>(second))->Row();
	int result = 0;
	switch (sSortColumn) {
		case kSortName:
			result = strcasecmp(a.name.String(), b.name.String());
			break;
		case kSortId:
			result = a.team < b.team ? -1 : (a.team > b.team ? 1 : 0);
			break;
		case kSortCpu:
			result = a.cpu < b.cpu ? -1 : (a.cpu > b.cpu ? 1 : 0);
			break;
		case kSortMemory:
			result = a.memory < b.memory ? -1 : (a.memory > b.memory ? 1 : 0);
			break;
		case kSortThreads:
			result = a.threads - b.threads;
			break;
	}
	return sSortDescending ? -result : result;
}


// A table of the mounted volumes: device, directory, type, total, available and used, the last
// with a bar and the percentage.
class FileSystemsView : public BView {
public:
	FileSystemsView()
		:
		BView("filesystems", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fSelected(-1)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(520, 100));
	}

	void
	Refresh()
	{
		fRows.clear();
		BVolumeRoster roster;
		BVolume volume;
		while (roster.GetNextVolume(&volume) == B_OK) {
			fs_info info;
			if (fs_stat_dev(volume.Device(), &info) != B_OK)
				continue;
			if (info.total_blocks == 0 || (info.flags & B_FS_IS_PERSISTENT) == 0)
				continue;
			Row row;
			row.device = info.device_name;
			if (row.device.Length() == 0)
				row.device = info.volume_name;
			BDirectory root;
			BPath path;
			if (volume.GetRootDirectory(&root) == B_OK && path.SetTo(&root, NULL) == B_OK)
				row.directory = path.Path();
			else
				row.directory = info.volume_name;
			row.name = info.volume_name;
			row.type = info.fsh_name;
			row.total = static_cast<double>(info.total_blocks) * info.block_size;
			row.free = static_cast<double>(info.free_blocks) * info.block_size;
			fRows.push_back(row);
		}
		if (fSelected >= static_cast<int32>(fRows.size()))
			fSelected = -1;
		Invalidate();
	}

	virtual void
	MouseDown(BPoint where)
	{
		int32 index = static_cast<int32>((where.y - kHeaderHeight) / kRowHeight);
		fSelected = where.y >= kHeaderHeight && index < static_cast<int32>(fRows.size())
			? index : -1;
		Invalidate();
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(bounds);
		BRect card(bounds.left + 1, bounds.top + 1, bounds.right - 1, bounds.bottom - 1);
		SetHighColor(CardColor());
		FillRoundRect(card, 8, 8);
		SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
		StrokeRoundRect(card, 8, 8);

		font_height height;
		be_plain_font->GetHeight(&height);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);

		// the right-hand columns have fixed widths; device and directory share what is left
		float barLeft = card.right - 140;
		float usedRight = barLeft - 10;
		float availableRight = usedRight - 74;
		float totalRight = availableRight - 78;
		float typeLeft = totalRight - 70 - 44;
		float directoryLeft = card.left + 12 + (typeLeft - card.left - 24) * 0.5f;
		float deviceLeft = card.left + 12;

		float baseline = kHeaderHeight / 2 + (height.ascent - height.descent) / 2;
		SetFont(be_bold_font);
		SetHighColor(text);
		DrawString("Device", BPoint(deviceLeft, baseline));
		DrawString("Directory", BPoint(directoryLeft, baseline));
		DrawString("Type", BPoint(typeLeft, baseline));
		_Right("Total", totalRight, baseline);
		_Right("Available", availableRight, baseline);
		_Right("Used", usedRight, baseline);
		SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
		StrokeLine(BPoint(card.left + 4, kHeaderHeight), BPoint(card.right - 4, kHeaderHeight));
		SetFont(be_plain_font);

		for (size_t i = 0; i < fRows.size(); i++) {
			const Row& row = fRows[i];
			float top = kHeaderHeight + i * kRowHeight;
			bool selected = static_cast<int32>(i) == fSelected;
			if (selected) {
				SetHighColor(ui_color(B_LIST_SELECTED_BACKGROUND_COLOR));
				FillRect(BRect(card.left + 3, top + 1, card.right - 3, top + kRowHeight - 1));
			}
			rgb_color rowText = selected ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR) : text;
			float rowBaseline = top + kRowHeight / 2 + (height.ascent - height.descent) / 2;
			SetHighColor(rowText);
			BString device = row.device;
			TruncateString(&device, B_TRUNCATE_MIDDLE, directoryLeft - deviceLeft - 12);
			DrawString(device.String(), BPoint(deviceLeft, rowBaseline));
			BString directory = row.directory;
			TruncateString(&directory, B_TRUNCATE_MIDDLE, typeLeft - directoryLeft - 12);
			DrawString(directory.String(), BPoint(directoryLeft, rowBaseline));
			DrawString(row.type.String(), BPoint(typeLeft, rowBaseline));
			double used = row.total - row.free;
			_Right(FormatBytes(row.total).String(), totalRight, rowBaseline);
			_Right(FormatBytes(row.free).String(), availableRight, rowBaseline);
			_Right(FormatBytes(used).String(), usedRight, rowBaseline);

			float fraction = row.total > 0 ? static_cast<float>(used / row.total) : 0;
			BRect bar(barLeft, top + 6, card.right - 12, top + kRowHeight - 6);
			SetHighColor(tint_color(CardColor(), B_DARKEN_1_TINT));
			FillRoundRect(bar, 3, 3);
			BRect filled = bar;
			filled.right = bar.left + bar.Width() * fraction;
			SetHighColor(kDiskColor);
			if (filled.Width() > 2)
				FillRoundRect(filled, 3, 3);
			BString percent = FormatPercent(fraction * 100);
			SetHighColor(rowText);
			DrawString(percent.String(),
				BPoint(bar.right - 6 - StringWidth(percent.String()), rowBaseline));
		}
	}

private:
	void
	_Right(const char* text, float edge, float baseline)
	{
		DrawString(text, BPoint(edge - StringWidth(text), baseline));
	}

	static const int32 kHeaderHeight = 32;
	static const int32 kRowHeight = 30;

	struct Row {
		BString device;
		BString directory;
		BString name;
		BString type;
		double total;
		double free;
	};

	std::vector<Row> fRows;
	int32 fSelected;
};


class VitalsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "VitalsWindow")
	VitalsWindow(int32 page = 0)
		:
		BWindow(BRect(100, 100, 1000, 640), "Vitals", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fRunner(NULL),
		fCpuCount(1),
		fLastSample(0),
		fLastNetworkReceive(0),
		fLastNetworkSend(0),
		fTicks(0)
	{
		system_info info;
		get_system_info(&info);
		fCpuCount = std::max<uint32>(1, info.cpu_count);
		fLastActive.resize(fCpuCount, 0);
		fCpu.resize(fCpuCount);

		_Build();
		_Sample();
		fSidebar->Select(std::max<int32>(0, std::min<int32>(page, fSidebar->CountItems() - 1)));
		fSidebar->MakeFocus();
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick), kInterval);
	}

	~VitalsWindow()
	{
		delete fRunner;
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgTick:
				_Sample();
				break;
			case kMsgPage:
			{
				int32 index = fSidebar->CurrentSelection();
				if (index >= 0)
					fPages->SetVisibleItem(index);
				// these pages only sample while shown, so they would stay empty until the
				// next tick that samples them
				if (index == 3)
					fFileSystems->Refresh();
				else if (index == 4)
					_RefreshProcesses();
				break;
			}
			case kMsgSearch:
			case kMsgSort:
				_RefreshProcesses();
				break;
			case kMsgQuitTeam:
			{
				team_id team = _SelectedTeam();
				if (team >= 0)
					BMessenger(NULL, team).SendMessage(B_QUIT_REQUESTED);
				break;
			}
			case kMsgKillTeam:
			{
				team_id team = _SelectedTeam();
				if (team < 0)
					break;
				BString text("Force quit ");
				text << _SelectedName() << "?\n\nUnsaved work in it is lost.";
				BAlert* alert = new BAlert("Kill", text.String(), "Cancel", "Force quit", NULL,
					B_WIDTH_AS_USUAL, B_WARNING_ALERT);
				alert->SetShortcut(0, B_ESCAPE);
				if (alert->Go() == 1)
					kill_team(team);
				break;
			}
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	void
	_Build()
	{
		fSidebar = new BListView("sidebar");
		fProcessorItem = new SidebarItem("Processor", kProcessorColor, &fCpuTotal, 100);
		fMemoryItem = new SidebarItem("Memory", kMemoryColor, &fMemoryUsed, 100);
		fNetworkItem = new SidebarItem("Network", kNetworkColor, &fNetworkReceive, 0);
		fSidebar->AddItem(fProcessorItem);
		fSidebar->AddItem(fMemoryItem);
		fSidebar->AddItem(fNetworkItem);
		fSidebar->AddItem(new SidebarItem("File systems", kDiskColor, NULL, 0));
		fSidebar->AddItem(new SidebarItem("Processes", kProcessorColor, NULL, 0));
		fSidebar->SetSelectionMessage(new BMessage(kMsgPage));
		fSidebar->Select(0);
		BScrollView* sidebar = new BScrollView("sidebarScroll", fSidebar, 0, false, false,
			B_NO_BORDER);
		sidebar->SetExplicitMinSize(BSize(210, 300));
		sidebar->SetExplicitMaxSize(BSize(210, B_SIZE_UNLIMITED));

		fPages = new BCardLayout();
		BView* pages = new BView("pages", 0, fPages);
		pages->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));

		// processor: the total, then one small graph for each CPU
		BView* processor = new BView("processor", 0);
		BGroupLayout* processorLayout = new BGroupLayout(B_VERTICAL, 10);
		processorLayout->SetInsets(14);
		processor->SetLayout(processorLayout);
		fProcessorGraph = new GraphView("cpu", kProcessorColor, &fCpuTotal, NULL, 100);
		processorLayout->AddView(fProcessorGraph, 3);
		BView* grid = new BView("cpus", 0);
		BGridLayout* gridLayout = new BGridLayout(10, 10);
		gridLayout->SetInsets(0);
		grid->SetLayout(gridLayout);
		for (uint32 i = 0; i < fCpuCount; i++) {
			GraphView* graph = new GraphView("cpu", kProcessorColor, &fCpu[i], NULL, 100);
			fCpuGraphs.push_back(graph);
			gridLayout->AddView(graph, i % 2, i / 2);
		}
		processorLayout->AddView(grid, 2);
		fProcessorStats = new StatsView("processorStats");
		processorLayout->AddView(fProcessorStats);
		fPages->AddView(processor);

		// memory
		BView* memory = new BView("memory", 0);
		BGroupLayout* memoryLayout = new BGroupLayout(B_VERTICAL, 10);
		memoryLayout->SetInsets(14);
		memory->SetLayout(memoryLayout);
		fMemoryGraph = new GraphView("memory", kMemoryColor, &fMemoryUsed, NULL, 100);
		memoryLayout->AddView(fMemoryGraph, 3);
		fSwapGraph = new GraphView("swap", kMemoryColor, &fSwapUsed, NULL, 100);
		memoryLayout->AddView(fSwapGraph, 1);
		fMemoryStats = new StatsView("memoryStats");
		memoryLayout->AddView(fMemoryStats);
		fPages->AddView(memory);

		// network
		BView* network = new BView("network", 0);
		BGroupLayout* networkLayout = new BGroupLayout(B_VERTICAL, 10);
		networkLayout->SetInsets(14);
		network->SetLayout(networkLayout);
		fNetworkGraph = new GraphView("network", kNetworkColor, &fNetworkReceive,
			&fNetworkSend);
		fNetworkGraph->SetSecondaryColor(kSendColor);
		networkLayout->AddView(fNetworkGraph, 3);
		fNetworkStats = new StatsView("networkStats");
		networkLayout->AddView(fNetworkStats);
		fPages->AddView(network);

		// file systems
		BView* files = new BView("files", 0);
		BGroupLayout* filesLayout = new BGroupLayout(B_VERTICAL, 10);
		filesLayout->SetInsets(14);
		files->SetLayout(filesLayout);
		fFileSystems = new FileSystemsView();
		filesLayout->AddView(fFileSystems);
		fPages->AddView(files);

		// processes
		BView* processes = new BView("processes", 0);
		BGroupLayout* processesLayout = new BGroupLayout(B_VERTICAL, 8);
		processesLayout->SetInsets(14);
		processes->SetLayout(processesLayout);
		fSearch = new BTextControl("search", NULL, "", new BMessage(kMsgSearch));
		fSearch->SetModificationMessage(new BMessage(kMsgSearch));
		processesLayout->AddView(fSearch);
		processesLayout->AddView(new ProcessHeader());
		fProcessList = new BListView("processList");
		fProcessList->SetFont(be_plain_font);
		BScrollView* scroll = new BScrollView("processScroll", fProcessList, 0, false, true);
		processesLayout->AddView(scroll);
		BView* buttons = new BView("buttons", 0);
		BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
		buttonsLayout->SetInsets(0);
		buttons->SetLayout(buttonsLayout);
		buttonsLayout->AddView(new BButton("Quit", new BMessage(kMsgQuitTeam)));
		buttonsLayout->AddView(new BButton("Force quit", new BMessage(kMsgKillTeam)));
		buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		processesLayout->AddView(buttons);
		fPages->AddView(processes);

		BGroupLayout* root = new BGroupLayout(B_HORIZONTAL, 0);
		SetLayout(root);
		root->AddView(sidebar);
		root->AddView(pages);
	}

	void
	_Sample()
	{
		bigtime_t now = system_time();
		bigtime_t elapsed = fLastSample == 0 ? kInterval : now - fLastSample;
		fLastSample = now;

		system_info info;
		get_system_info(&info);

		// CPU: the active time of each processor since the last sample
		std::vector<cpu_info> cpus(fCpuCount);
		get_cpu_info(0, fCpuCount, &cpus[0]);
		float total = 0;
		for (uint32 i = 0; i < fCpuCount; i++) {
			float percent = 0;
			if (fTicks > 0) {
				percent = 100.0f * static_cast<float>(cpus[i].active_time - fLastActive[i])
					/ static_cast<float>(elapsed);
				percent = std::max(0.0f, std::min(100.0f, percent));
			}
			fLastActive[i] = cpus[i].active_time;
			fCpu[i].Add(percent);
			total += percent;
		}
		fCpuTotal.Add(total / fCpuCount);
		fCpuFrequency = cpus[0].current_frequency / 1000000;

		// memory, in pages
		double pageSize = B_PAGE_SIZE;
		double memoryTotal = static_cast<double>(info.max_pages) * pageSize;
		double memoryUsed = static_cast<double>(info.used_pages) * pageSize;
		double memoryCached = static_cast<double>(info.cached_pages) * pageSize;
		double swapTotal = static_cast<double>(info.max_swap_pages) * pageSize;
		double swapUsed = swapTotal - static_cast<double>(info.free_swap_pages) * pageSize;
		fMemoryUsed.Add(memoryTotal > 0 ? 100.0f * memoryUsed / memoryTotal : 0);
		fSwapUsed.Add(swapTotal > 0 ? 100.0f * swapUsed / swapTotal : 0);

		// network, summed over the interfaces that are not the loopback
		uint64 receive = 0, send = 0;
		BNetworkRoster& roster = BNetworkRoster::Default();
		uint32 cookie = 0;
		BNetworkInterface interface;
		while (roster.GetNextInterface(&cookie, interface) == B_OK) {
			if ((interface.Flags() & IFF_LOOPBACK) != 0)
				continue;
			ifreq_stats stats;
			if (interface.GetStats(stats) == B_OK) {
				receive += stats.receive.bytes;
				send += stats.send.bytes;
			}
		}
		float seconds = static_cast<float>(elapsed) / 1000000.0f;
		float receiveRate = 0, sendRate = 0;
		if (fTicks > 0 && receive >= fLastNetworkReceive && send >= fLastNetworkSend) {
			receiveRate = static_cast<float>(receive - fLastNetworkReceive) / seconds;
			sendRate = static_cast<float>(send - fLastNetworkSend) / seconds;
		}
		fLastNetworkReceive = receive;
		fLastNetworkSend = send;
		fNetworkReceive.Add(receiveRate);
		fNetworkSend.Add(sendRate);

		// sidebar values and captions
		fProcessorItem->SetValue(FormatPercent(fCpuTotal.Last()));
		fMemoryItem->SetValue(FormatPercent(fMemoryUsed.Last()));
		BString rate;
		rate << FormatBytes(receiveRate) << "/s";
		fNetworkItem->SetValue(rate);
		fSidebar->Invalidate();

		BString caption("Processor  ");
		caption << FormatPercent(fCpuTotal.Last());
		fProcessorGraph->SetCaption(caption);
		for (uint32 i = 0; i < fCpuGraphs.size(); i++) {
			BString cpuCaption("CPU ");
			cpuCaption << (i + 1) << "  " << FormatPercent(fCpu[i].Last());
			fCpuGraphs[i]->SetCaption(cpuCaption);
		}
		fProcessorStats->Clear();
		BString value;
		value << info.used_teams;
		fProcessorStats->Add("Teams", value);
		value = "";
		value << info.used_threads;
		fProcessorStats->Add("Threads", value);
		fProcessorStats->Add("Up", FormatDuration(now));
		value = "";
		value << fCpuFrequency << " MHz";
		fProcessorStats->Add("Frequency", value);

		BString memoryCaption("Memory  ");
		memoryCaption << FormatBytes(memoryUsed) << " of " << FormatBytes(memoryTotal) << "  ("
			<< FormatPercent(fMemoryUsed.Last()) << ")";
		fMemoryGraph->SetCaption(memoryCaption);
		BString swapCaption("Swap  ");
		swapCaption << FormatBytes(swapUsed) << " of " << FormatBytes(swapTotal);
		fSwapGraph->SetCaption(swapCaption);
		fMemoryStats->Clear();
		fMemoryStats->Add("Used", FormatBytes(memoryUsed));
		fMemoryStats->Add("Cached", FormatBytes(memoryCached));
		fMemoryStats->Add("Free", FormatBytes(memoryTotal - memoryUsed));
		value = "";
		value << static_cast<int64>(info.page_faults);
		fMemoryStats->Add("Page faults", value);

		BString networkCaption("Network  receiving ");
		networkCaption << FormatBytes(receiveRate) << "/s, sending " << FormatBytes(sendRate)
			<< "/s";
		fNetworkGraph->SetCaption(networkCaption);
		fNetworkStats->Clear();
		fNetworkStats->Add("Received", FormatBytes(static_cast<double>(receive)));
		fNetworkStats->Add("Sent", FormatBytes(static_cast<double>(send)));

		// only the visible page is redrawn, and the heavy pages only sample when shown
		int32 page = fSidebar->CurrentSelection();
		if (page == 3 && fTicks % 5 == 0)
			fFileSystems->Refresh();
		if (page == 4)
			_RefreshProcesses();
		// a parent's Invalidate() does not redraw children that draw themselves
		if (page == 0) {
			fProcessorGraph->Invalidate();
			for (size_t i = 0; i < fCpuGraphs.size(); i++)
				fCpuGraphs[i]->Invalidate();
			fProcessorStats->Invalidate();
		} else if (page == 1) {
			fMemoryGraph->Invalidate();
			fSwapGraph->Invalidate();
			fMemoryStats->Invalidate();
		} else if (page == 2) {
			fNetworkGraph->Invalidate();
			fNetworkStats->Invalidate();
		}
		fTicks++;
	}

	team_id
	_SelectedTeam()
	{
		int32 index = fProcessList->CurrentSelection();
		if (index < 0)
			return -1;
		return static_cast<ProcessItem*>(fProcessList->ItemAt(index))->Row().team;
	}

	BString
	_SelectedName()
	{
		int32 index = fProcessList->CurrentSelection();
		if (index < 0)
			return BString();
		return static_cast<ProcessItem*>(fProcessList->ItemAt(index))->Row().name;
	}

	ProcessItem*
	_ItemFor(team_id team)
	{
		for (int32 i = 0; i < fProcessList->CountItems(); i++) {
			ProcessItem* item = static_cast<ProcessItem*>(fProcessList->ItemAt(i));
			if (item->Row().team == team)
				return item;
		}
		return NULL;
	}

	void
	_RefreshProcesses()
	{
		bigtime_t now = system_time();
		bigtime_t elapsed = fLastProcessSample == 0 ? kInterval : now - fLastProcessSample;
		bool first = fLastProcessSample == 0;
		fLastProcessSample = now;
		team_id selected = _SelectedTeam();

		for (int32 i = 0; i < fProcessList->CountItems(); i++)
			static_cast<ProcessItem*>(fProcessList->ItemAt(i))->Row().seen = false;

		BString filter = fSearch->Text();
		int32 cookie = 0;
		team_info team;
		while (get_next_team_info(&cookie, &team) == B_OK) {
			BString name = _TeamName(team);
			ProcessItem* item = _ItemFor(team.team);
			if (filter.Length() > 0 && name.IFindFirst(filter) < 0) {
				if (item != NULL) {
					fProcessList->RemoveItem(item);
					delete item;
				}
				continue;
			}
			if (item == NULL) {
				item = new ProcessItem(team.team);
				fProcessList->AddItem(item);
			}
			ProcessRow& row = item->Row();
			row.seen = true;
			row.name = name;
			row.threads = team.thread_count;

			team_usage_info usage;
			bigtime_t used = 0;
			if (team.team == 1) {
				// the kernel team owns the idle threads, which only count unused time
				int32 threadCookie = 0;
				thread_info thread;
				while (get_next_thread_info(team.team, &threadCookie, &thread) == B_OK) {
					if (strncmp(thread.name, "idle thread", 11) != 0)
						used += thread.user_time + thread.kernel_time;
				}
			} else if (get_team_usage_info(team.team, B_TEAM_USAGE_SELF, &usage) == B_OK)
				used = usage.user_time + usage.kernel_time;
			row.cpu = first || row.lastTime == 0 ? 0
				: 100.0f * static_cast<float>(used - row.lastTime) / static_cast<float>(elapsed);
			row.cpu = std::max(0.0f, row.cpu);
			row.lastTime = used;

			int64 memory = 0;
			ssize_t areaCookie = 0;
			area_info area;
			while (get_next_area_info(team.team, &areaCookie, &area) == B_OK)
				memory += area.ram_size;
			row.memory = memory;
		}

		for (int32 i = fProcessList->CountItems() - 1; i >= 0; i--) {
			ProcessItem* item = static_cast<ProcessItem*>(fProcessList->ItemAt(i));
			if (!item->Row().seen) {
				fProcessList->RemoveItem(i);
				delete item;
			}
		}
		fProcessList->SortItems(CompareProcesses);
		if (selected >= 0) {
			ProcessItem* item = _ItemFor(selected);
			if (item != NULL)
				fProcessList->Select(fProcessList->IndexOf(item));
		}
		fProcessList->Invalidate();
	}

	// the name of the application when it has one, else the first word of the arguments
	BString
	_TeamName(const team_info& team)
	{
		app_info info;
		if (be_roster->GetRunningAppInfo(team.team, &info) == B_OK) {
			BEntry entry(&info.ref);
			char name[B_FILE_NAME_LENGTH];
			if (entry.GetName(name) == B_OK)
				return BString(name);
		}
		BString arguments(team.args);
		int32 space = arguments.FindFirst(' ');
		if (space > 0)
			arguments.Truncate(space);
		int32 slash = arguments.FindLast('/');
		if (slash >= 0)
			arguments.Remove(0, slash + 1);
		if (arguments.Length() == 0)
			arguments << "team " << team.team;
		return arguments;
	}

	BMessageRunner* fRunner;
	uint32 fCpuCount;
	bigtime_t fLastSample;
	bigtime_t fLastProcessSample = 0;
	uint64 fLastNetworkReceive;
	uint64 fLastNetworkSend;
	int32 fTicks;
	int32 fCpuFrequency = 0;
	std::vector<bigtime_t> fLastActive;

	History fCpuTotal;
	std::vector<History> fCpu;
	History fMemoryUsed;
	History fSwapUsed;
	History fNetworkReceive;
	History fNetworkSend;

	BListView* fSidebar;
	SidebarItem* fProcessorItem;
	SidebarItem* fMemoryItem;
	SidebarItem* fNetworkItem;
	BCardLayout* fPages;
	GraphView* fProcessorGraph;
	std::vector<GraphView*> fCpuGraphs;
	StatsView* fProcessorStats;
	GraphView* fMemoryGraph;
	GraphView* fSwapGraph;
	StatsView* fMemoryStats;
	GraphView* fNetworkGraph;
	StatsView* fNetworkStats;
	FileSystemsView* fFileSystems;
	BTextControl* fSearch;
	BListView* fProcessList;
};


class VitalsApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "VitalsApp")
	VitalsApp(int32 page)
		:
		BApplication(kSignature),
		fPage(page)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		(new VitalsWindow(fPage))->Show();
	}

private:
	int32 fPage;
};


// "Vitals --page 4" opens on the fifth page: Processor, Memory, Network, File systems, Processes.
int
main(int argc, char** argv)
{
	int32 page = 0;
	if (argc == 3 && strcmp(argv[1], "--page") == 0)
		page = atoi(argv[2]);
	Nocturne::Log::Start("Vitals");
	try {
		VitalsApp app(page);
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
