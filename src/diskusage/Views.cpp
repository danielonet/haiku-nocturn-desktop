/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "Views.h"

#include <math.h>

#include <Entry.h>
#include <Font.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <NodeInfo.h>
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
static const float kListRow = 28;
static const float kListTop = 34;
// the rings of the chart, as parts of its radius
static const int32 kLevels = 4;
static const float kRingEdges[kLevels + 1] = {0.34f, 0.56f, 0.71f, 0.86f, 1.0f};
// smaller parts of a circle than this are not drawn
static const float kSmallest = 0.004f;


static rgb_color
SliceColor(const Slice& slice, int32 index)
{
	return slice.node == NULL ? kOtherColor : kChartColors[index % kChartColorCount];
}


rgb_color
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


BBitmap*
NodeIcon(const Node* node, int32 size)
{
	entry_ref ref;
	if (node == NULL || get_ref_for_path(node->Path(), &ref) != B_OK)
		return NULL;
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	if (BNodeInfo::GetTrackerIcon(&ref, icon, icon_size(size)) != B_OK) {
		delete icon;
		return NULL;
	}
	return icon;
}


BString
Grouped(off_t number)
{
	BString string;
	string << number;
	for (int32 at = string.Length() - 3; at > 0; at -= 3)
		string.Insert(",", at);
	return string;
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
	fCurrent(-1),
	fIcon(NULL)
{
	SetExplicitMinSize(BSize(220, 200));
	SetExplicitMaxSize(BSize(220, B_SIZE_UNLIMITED));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR, B_DARKEN_1_TINT);
}


DisksView::~DisksView()
{
	for (size_t i = 0; i < fDisks.size(); i++)
		delete fDisks[i].icon;
	delete fIcon;
}


void
DisksView::SetInspected(const Node* node)
{
	delete fIcon;
	fIcon = NodeIcon(node, B_LARGE_ICON);
	fName = node != NULL ? node->name : BString();
	fPath = node != NULL ? node->Path() : BString();
	Invalidate();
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

	if (fPath.IsEmpty())
		return;
	float top = kDiskTop + fDisks.size() * kDiskRow + 8;
	SetLowColor(back);
	DrawText(this, "INSPECTED ITEM", BPoint(12, top + 12), 10, dim, true, width - 80);
	DrawText(this, "SELECTED", BPoint(width - 66, top + 12), 10, accent, true, 60);
	rgb_color row = Blend(panel, text, 0.06f);
	SetHighColor(row);
	FillRect(BRect(4, top + 20, width - 4, top + 68));
	SetLowColor(row);
	if (fIcon != NULL) {
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fIcon, BPoint(12, top + 28));
		SetDrawingMode(B_OP_COPY);
	}
	DrawText(this, fName, BPoint(52, top + 40), 12, text, false, width - 60);
	DrawText(this, fPath, BPoint(52, top + 57), 10, dim, false, width - 60);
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
	fSelected(NULL),
	fRadius(0)
{
	SetExplicitMinSize(BSize(200, 200));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


void
RingView::SetFolder(Node* folder, const Node* selected)
{
	fFolder = folder;
	fSelected = selected;
	fParts.clear();
	if (folder != NULL && folder->size > 0) {
		std::vector<Slice> slices;
		MakeSlices(folder, slices);
		float from = 0;
		for (size_t i = 0; i < slices.size(); i++) {
			float to = from + float(slices[i].size) / folder->size;
			rgb_color color = SliceColor(slices[i], i);
			Part part = {from, to, kRingEdges[0], kRingEdges[1], slices[i].node, color, 0};
			fParts.push_back(part);
			if (slices[i].node != NULL)
				_AddParts(slices[i].node, from, 1, color);
			from = to;
		}
	}
	Invalidate();
}


// the rings further out: what is inside the folders of the ring before
void
RingView::_AddParts(Node* node, float from, int32 level, rgb_color color)
{
	if (level >= kLevels)
		return;
	for (int32 i = 0; i < node->children.CountItems(); i++) {
		Node* child = node->children.ItemAt(i);
		float share = float(child->size) / fFolder->size;
		if (share < kSmallest)
			break;
		Part part = {from, from + share, kRingEdges[level], kRingEdges[level + 1], child, color,
			level};
		fParts.push_back(part);
		_AddParts(child, from, level + 1, color);
		from += share;
	}
}


void
RingView::SetScanning(const char* title, const char* detail)
{
	fFolder = NULL;
	fParts.clear();
	fTitle = title;
	fDetail = detail;
	Invalidate();
}


Node*
RingView::NodeAt(int32 index) const
{
	if (index < 0 || index >= static_cast<int32>(fParts.size()))
		return NULL;
	return fParts[index].node;
}


BPoint
RingView::_Point(float turn, float radius) const
{
	// a turn of 0 is at the top, and it runs clockwise
	float angle = turn * 2 * M_PI;
	return BPoint(fMiddle.x + radius * sinf(angle), fMiddle.y - radius * cosf(angle));
}


void
RingView::_Sector(const Part& part, float grow, rgb_color color, bool outline)
{
	float inner = part.inner * fRadius - grow;
	float outer = part.outer * fRadius + grow;
	float span = part.to - part.from;
	int32 steps = std::max<int32>(2, int32(span * 180));
	std::vector<BPoint> points;
	for (int32 i = 0; i <= steps; i++)
		points.push_back(_Point(part.from + span * i / steps, outer));
	for (int32 i = steps; i >= 0; i--)
		points.push_back(_Point(part.from + span * i / steps, inner));

	SetHighColor(color);
	FillPolygon(&points[0], points.size());
	if (!outline)
		return;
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

	const Part* selected = NULL;
	for (size_t i = 0; i < fParts.size(); i++) {
		const Part& part = fParts[i];
		if (fSelected != NULL && part.node == fSelected)
			selected = &part;
		else
			_Sector(part, 0, Blend(part.color, panel, part.level * 0.17f), true);
	}

	if (selected != NULL) {
		// drawn last, bright and with a glow
		SetDrawingMode(B_OP_ALPHA);
		for (int32 ring = 3; ring > 0; ring--) {
			rgb_color glow = selected->color;
			glow.alpha = 30;
			_Sector(*selected, ring * 3, glow, false);
		}
		SetDrawingMode(B_OP_COPY);
		_Sector(*selected, 0, Blend(selected->color, text, 0.18f), true);

		// its name on it, where there is room
		float radius = (selected->inner + selected->outer) / 2 * fRadius;
		BFont font(be_bold_font);
		font.SetSize(11);
		float width = font.StringWidth(selected->node->name);
		if ((selected->to - selected->from) * 2 * M_PI * radius > width + 8) {
			BPoint at = _Point((selected->from + selected->to) / 2, radius);
			SetFont(&font);
			SetDrawingMode(B_OP_OVER);
			SetHighColor(panel);
			DrawString(selected->node->name, BPoint(at.x - width / 2, at.y + 4));
			SetDrawingMode(B_OP_COPY);
		}
	}

	_Center(SizeString(fFolder->size), fMiddle.y + 2, std::max(fRadius * 0.11f, 11.0f), text);
	// the two lines move together in a small hole
	_Center(fFolder->parent == NULL ? "all folders" : "\xe2\x80\xb9 Up",
		fMiddle.y + std::min(18.0f, fRadius * 0.16f), 11, dim);
}


int32
RingView::_PartAt(BPoint where) const
{
	float dx = where.x - fMiddle.x;
	float dy = where.y - fMiddle.y;
	float distance = sqrtf(dx * dx + dy * dy) / fRadius;
	float turn = atan2f(dx, -dy) / (2 * M_PI);
	if (turn < 0)
		turn += 1;
	for (size_t i = 0; i < fParts.size(); i++) {
		const Part& part = fParts[i];
		if (turn >= part.from && turn < part.to && distance >= part.inner
			&& distance < part.outer) {
			return i;
		}
	}
	return -1;
}


void
RingView::MouseDown(BPoint where)
{
	float dx = where.x - fMiddle.x;
	float dy = where.y - fMiddle.y;
	if (fFolder != NULL && sqrtf(dx * dx + dy * dy) < fRadius * kRingEdges[0]) {
		Window()->PostMessage(kMsgUp);
		return;
	}
	int32 index = _PartAt(where);
	if (index < 0 || fParts[index].node == NULL)
		return;
	int32 clicks = 1;
	Window()->CurrentMessage()->FindInt32("clicks", &clicks);
	BMessage message(clicks > 1 && fParts[index].node == fSelected
		? kMsgNodeOpened : kMsgNodeChosen);
	message.AddPointer("source", this);
	message.AddInt32("index", index);
	Window()->PostMessage(&message);
}


//	#pragma mark - LargestView


LargestView::LargestView()
	:
	BView("largest", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelected(NULL)
{
	// in a low window the list gives up rows, so that the info panel still fits
	SetExplicitMinSize(BSize(200, kListTop + 3 * kListRow));
	// the info panel stays right under the list
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kListTop + 7 * kListRow));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


LargestView::~LargestView()
{
	_DeleteIcons();
}


void
LargestView::_DeleteIcons()
{
	for (size_t i = 0; i < fIcons.size(); i++)
		delete fIcons[i];
	fIcons.clear();
}


void
LargestView::SetFolder(Node* folder, const Node* selected)
{
	_DeleteIcons();
	MakeSlices(folder, fSlices);
	for (size_t i = 0; i < fSlices.size(); i++)
		fIcons.push_back(NodeIcon(fSlices[i].node, B_MINI_ICON));
	fSelected = selected;
	fTitle = "";
	if (folder != NULL) {
		fTitle = "Largest in ";
		fTitle << (folder->parent == NULL ? "all folders" : folder->name.String());
	}
	Invalidate();
}


Node*
LargestView::NodeAt(int32 index) const
{
	if (index < 0 || index >= static_cast<int32>(fSlices.size()))
		return NULL;
	return fSlices[index].node;
}


void
LargestView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = Blend(text, panel, 0.4f);
	float width = Bounds().Width();

	SetLowColor(panel);
	DrawText(this, fTitle, BPoint(10, 22), 12, text, true, width - 20);

	for (size_t i = 0; i < fSlices.size(); i++) {
		const Slice& slice = fSlices[i];
		float top = kListTop + i * kListRow;
		// only whole rows
		if (top + kListRow > Bounds().Height() + 1)
			break;
		rgb_color row = panel;
		if (fSelected != NULL && slice.node == fSelected) {
			row = Blend(panel, text, 0.1f);
			SetHighColor(row);
			FillRect(BRect(0, top, width, top + kListRow - 2));
		}
		SetLowColor(row);
		if (fIcons[i] != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(fIcons[i], BPoint(10, top + 5));
			SetDrawingMode(B_OP_COPY);
		}

		BString size(SizeString(slice.size));
		BFont font(be_plain_font);
		font.SetSize(11);
		float sizeWidth = font.StringWidth(size);
		DrawText(this, slice.name, BPoint(34, top + 18), 12,
			slice.node != NULL ? text : dim, false, width - sizeWidth - 54);
		DrawText(this, size, BPoint(width - 10 - sizeWidth, top + 18), 11, dim, false,
			sizeWidth + 1);
	}
}


void
LargestView::MouseDown(BPoint where)
{
	int32 index = int32((where.y - kListTop) / kListRow);
	if (where.y < kListTop || kListTop + (index + 1) * kListRow > Bounds().Height() + 1
		|| NodeAt(index) == NULL)
		return;
	int32 clicks = 1;
	Window()->CurrentMessage()->FindInt32("clicks", &clicks);
	BMessage message(clicks > 1 && NodeAt(index) == fSelected ? kMsgNodeOpened : kMsgNodeChosen);
	message.AddPointer("source", this);
	message.AddInt32("index", index);
	Window()->PostMessage(&message);
}
