/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Views.h"

#include <math.h>

#include <ControlLook.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <Window.h>


// the chart colors of the design, in the order of the slices; "Other" has its own
static const rgb_color kChartColors[] = {
	{224, 160, 16, 255},
	{91, 155, 213, 255},
	{89, 180, 138, 255},
	{165, 139, 219, 255},
	{224, 128, 74, 255},
	{217, 96, 90, 255}
};
static const rgb_color kOtherColor = {107, 115, 130, 255};
static const int32 kChartColorCount = B_COUNT_OF(kChartColors);

static const float kDiskRow = 62;
static const float kDiskTop = 30;
static const float kListRow = 38;
static const float kListTop = 34;


static rgb_color
SliceColor(const Slice& slice, int32 index)
{
	return slice.node == NULL ? kOtherColor : kChartColors[index % kChartColorCount];
}


static rgb_color
Blend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = uint8(from.red + (to.red - from.red) * amount);
	color.green = uint8(from.green + (to.green - from.green) * amount);
	color.blue = uint8(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}


static void
DrawText(BView* view, const char* text, BPoint at, float size, rgb_color color, bool bold,
	float width)
{
	BFont font(bold ? be_bold_font : be_plain_font);
	font.SetSize(size);
	view->SetFont(&font);
	view->SetHighColor(color);
	BString fitted(text);
	font.TruncateString(&fitted, B_TRUNCATE_MIDDLE, width);
	view->DrawString(fitted, at);
}


static void
DrawBar(BView* view, BRect frame, float part, rgb_color color, rgb_color track)
{
	view->SetHighColor(track);
	view->FillRect(frame);
	frame.right = frame.left + frame.Width() * std::min(part, 1.0f);
	view->SetHighColor(color);
	view->FillRect(frame);
}


BString
SizeString(off_t size)
{
	static const char* const kUnits[] = {"KiB", "MiB", "GiB", "TiB"};
	BString string;
	if (size < 1024) {
		string.SetToFormat("%" B_PRIdOFF " B", size);
		return string;
	}
	double value = size / 1024.0;
	size_t unit = 0;
	while (value >= 1000 && unit + 1 < B_COUNT_OF(kUnits)) {
		value /= 1024;
		unit++;
	}
	string.SetToFormat("%.1f %s", value, kUnits[unit]);
	return string;
}


void
MakeSlices(Node* folder, std::vector<Slice>& slices)
{
	slices.clear();
	if (folder == NULL)
		return;
	off_t rest = 0;
	for (int32 i = 0; i < folder->children.CountItems(); i++) {
		Node* child = folder->children.ItemAt(i);
		if (child->size == 0)
			continue;
		if (static_cast<int32>(slices.size()) < kChartColorCount) {
			Slice slice = {child->name, child->size, child};
			slices.push_back(slice);
		} else
			rest += child->size;
	}
	if (rest > 0) {
		Slice other = {"Other", rest, NULL};
		slices.push_back(other);
	}
}


//	#pragma mark - DisksView


DisksView::DisksView()
	:
	BView("disks", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fCurrent(-1)
{
	SetExplicitMinSize(BSize(180, 120));
	SetExplicitMaxSize(BSize(180, B_SIZE_UNLIMITED));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR, B_DARKEN_1_TINT);
}


DisksView::~DisksView()
{
	for (size_t i = 0; i < fDisks.size(); i++)
		delete fDisks[i].icon;
}


void
DisksView::SetDisks(const std::vector<Disk>& disks, dev_t current)
{
	for (size_t i = 0; i < fDisks.size(); i++)
		delete fDisks[i].icon;
	fDisks = disks;
	fCurrent = current;
	Invalidate();
}


void
DisksView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = Blend(text, panel, 0.4f);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color back = ViewColor();

	SetLowColor(back);
	DrawText(this, "DISKS", BPoint(12, 20), 10, dim, true, 150);

	float width = Bounds().Width();
	for (size_t i = 0; i < fDisks.size(); i++) {
		const Disk& disk = fDisks[i];
		float top = kDiskTop + i * kDiskRow;
		rgb_color row = back;
		if (disk.device == fCurrent) {
			row = Blend(panel, text, 0.06f);
			SetHighColor(row);
			FillRect(BRect(4, top, width - 4, top + kDiskRow - 4));
			SetHighColor(accent);
			FillRect(BRect(4, top, 6, top + kDiskRow - 4));
		}
		SetLowColor(row);
		if (disk.icon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(disk.icon, BPoint(12, top + 6));
			SetDrawingMode(B_OP_COPY);
		}
		DrawText(this, disk.name, BPoint(52, top + 19), 12, text, true, width - 60);
		DrawBar(this, BRect(52, top + 27, width - 14, top + 31),
			disk.capacity > 0 ? float(disk.used) / disk.capacity : 0, accent,
			Blend(panel, text, 0.14f));
		BString used(SizeString(disk.used));
		used << " of " << SizeString(disk.capacity) << " used";
		DrawText(this, used, BPoint(12, top + 50), 10, dim, false, width - 20);
	}
}


void
DisksView::MouseDown(BPoint where)
{
	int32 index = int32((where.y - kDiskTop) / kDiskRow);
	if (where.y < kDiskTop || index >= static_cast<int32>(fDisks.size()))
		return;
	BMessage message(kMsgDiskChosen);
	message.AddInt32("device", fDisks[index].device);
	Window()->PostMessage(&message);
}


//	#pragma mark - RingView


RingView::RingView()
	:
	BView("rings", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE | B_SUBPIXEL_PRECISE),
	fFolder(NULL),
	fSelected(0),
	fRadius(0)
{
	SetExplicitMinSize(BSize(330, 330));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
RingView::SetFolder(Node* folder, int32 selected)
{
	fFolder = folder;
	fSelected = selected;
	MakeSlices(folder, fSlices);
	Invalidate();
}


void
RingView::SetScanning(const char* title, const char* detail)
{
	fFolder = NULL;
	fSlices.clear();
	fTitle = title;
	fDetail = detail;
	Invalidate();
}


BPoint
RingView::_Point(float turn, float radius) const
{
	// a turn of 0 is at the top, and it runs clockwise
	float angle = turn * 2 * M_PI;
	return BPoint(fMiddle.x + radius * sinf(angle), fMiddle.y - radius * cosf(angle));
}


void
RingView::_Sector(float from, float to, float inner, float outer, rgb_color color)
{
	int32 steps = std::max(2, int32((to - from) * 180));
	std::vector<BPoint> points;
	for (int32 i = 0; i <= steps; i++)
		points.push_back(_Point(from + (to - from) * i / steps, outer));
	for (int32 i = steps; i >= 0; i--)
		points.push_back(_Point(from + (to - from) * i / steps, inner));

	SetHighColor(color);
	FillPolygon(&points[0], points.size());
	SetHighColor(ViewColor());
	SetPenSize(1.5);
	StrokePolygon(&points[0], points.size(), true);
	SetPenSize(1);
}


void
RingView::_Center(const char* text, float y, float size, rgb_color color)
{
	BFont font(be_plain_font);
	font.SetSize(size);
	SetFont(&font);
	BString fitted(text);
	font.TruncateString(&fitted, B_TRUNCATE_MIDDLE, Bounds().Width() - 20);
	SetHighColor(color);
	DrawString(fitted, BPoint(fMiddle.x - font.StringWidth(fitted) / 2, y));
}


void
RingView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = Blend(text, panel, 0.4f);

	BRect bounds = Bounds();
	fMiddle.Set(floorf(bounds.Width() / 2), floorf(bounds.Height() / 2));
	fRadius = std::min(bounds.Width(), bounds.Height()) / 2 - 16;
	SetLowColor(panel);

	if (fFolder == NULL) {
		_Center(fTitle, fMiddle.y - 6, 15, text);
		_Center(fDetail, fMiddle.y + 16, 11, dim);
		return;
	}

	off_t total = fFolder->size;
	float from = 0;
	for (size_t i = 0; total > 0 && i < fSlices.size(); i++) {
		const Slice& slice = fSlices[i];
		float to = from + float(slice.size) / total;
		rgb_color color = SliceColor(slice, i);
		bool selected = static_cast<int32>(i) == fSelected;
		if (selected) {
			// the glow of the selected slice
			SetDrawingMode(B_OP_ALPHA);
			for (int32 ring = 3; ring > 0; ring--) {
				rgb_color glow = color;
				glow.alpha = 26;
				_Sector(from, to, fRadius * 0.43f - ring * 2, fRadius + ring * 3, glow);
			}
			SetDrawingMode(B_OP_COPY);
		}
		_Sector(from, to, fRadius * 0.45f, fRadius * 0.75f,
			selected ? Blend(color, text, 0.12f) : color);

		// the outer ring: what is in this slice
		if (slice.node != NULL) {
			float start = from;
			Node* node = slice.node;
			for (int32 j = 0; j < node->children.CountItems(); j++) {
				float share = float(node->children.ItemAt(j)->size) / total;
				if (share < 0.006f)
					break;
				_Sector(start, start + share, fRadius * 0.77f, fRadius * 0.98f,
					Blend(color, panel, selected ? 0.3f : 0.45f));
				start += share;
			}
		}
		from = to;
	}

	_Center(SizeString(total), fMiddle.y + 3, fRadius * 0.15f, text);
	BString in("in ");
	in << (fFolder->parent == NULL ? "all folders" : fFolder->name.String());
	BString fitted(in);
	be_plain_font->TruncateString(&fitted, B_TRUNCATE_MIDDLE, fRadius * 0.75f);
	_Center(fitted, fMiddle.y + 22, 11, dim);
}


int32
RingView::_SliceAt(BPoint where) const
{
	if (fFolder == NULL || fFolder->size == 0)
		return -1;
	float dx = where.x - fMiddle.x;
	float dy = where.y - fMiddle.y;
	float distance = sqrtf(dx * dx + dy * dy);
	if (distance < fRadius * 0.45f || distance > fRadius)
		return -1;
	float turn = atan2f(dx, -dy) / (2 * M_PI);
	if (turn < 0)
		turn += 1;
	float to = 0;
	for (size_t i = 0; i < fSlices.size(); i++) {
		to += float(fSlices[i].size) / fFolder->size;
		if (turn < to)
			return i;
	}
	return -1;
}


void
RingView::MouseDown(BPoint where)
{
	float dx = where.x - fMiddle.x;
	float dy = where.y - fMiddle.y;
	if (fFolder != NULL && sqrtf(dx * dx + dy * dy) < fRadius * 0.4f) {
		Window()->PostMessage(kMsgUp);
		return;
	}
	int32 index = _SliceAt(where);
	if (index < 0)
		return;
	int32 clicks = 1;
	Window()->CurrentMessage()->FindInt32("clicks", &clicks);
	BMessage message(clicks > 1 && index == fSelected ? kMsgSliceOpened : kMsgSliceChosen);
	message.AddInt32("index", index);
	Window()->PostMessage(&message);
}


//	#pragma mark - LargestView


LargestView::LargestView()
	:
	BView("largest", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelected(0)
{
	SetExplicitMinSize(BSize(190, kListTop + 7 * kListRow));
	SetExplicitMaxSize(BSize(230, B_SIZE_UNLIMITED));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
LargestView::SetFolder(Node* folder, int32 selected)
{
	MakeSlices(folder, fSlices);
	fSelected = selected;
	fTitle = "";
	if (folder != NULL) {
		fTitle = "Largest in ";
		fTitle << (folder->parent == NULL ? "all folders" : folder->name.String());
	}
	Invalidate();
}


void
LargestView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = Blend(text, panel, 0.4f);
	float width = Bounds().Width();

	SetLowColor(panel);
	DrawText(this, fTitle, BPoint(8, 22), 11, dim, true, width - 16);

	for (size_t i = 0; i < fSlices.size(); i++) {
		const Slice& slice = fSlices[i];
		float top = kListTop + i * kListRow;
		rgb_color row = panel;
		if (static_cast<int32>(i) == fSelected) {
			row = Blend(panel, text, 0.08f);
			SetHighColor(row);
			FillRect(BRect(0, top, width, top + kListRow - 3));
		}
		SetLowColor(row);

		BString size(SizeString(slice.size));
		BFont font(be_plain_font);
		font.SetSize(11);
		float sizeWidth = font.StringWidth(size);
		DrawText(this, slice.name, BPoint(8, top + 17), 12, text, false,
			width - sizeWidth - 26);
		DrawText(this, size, BPoint(width - 8 - sizeWidth, top + 17), 11, dim, false,
			sizeWidth + 1);
		DrawBar(this, BRect(8, top + 25, width - 8, top + 28),
			float(slice.size) / fSlices[0].size, SliceColor(slice, i),
			Blend(panel, text, 0.14f));
	}
}


void
LargestView::MouseDown(BPoint where)
{
	int32 index = int32((where.y - kListTop) / kListRow);
	if (where.y < kListTop || index >= static_cast<int32>(fSlices.size()))
		return;
	int32 clicks = 1;
	Window()->CurrentMessage()->FindInt32("clicks", &clicks);
	BMessage message(clicks > 1 && index == fSelected ? kMsgSliceOpened : kMsgSliceChosen);
	message.AddInt32("index", index);
	Window()->PostMessage(&message);
}
