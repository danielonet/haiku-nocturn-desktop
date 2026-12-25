/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FileSystemsView.h"

#include <stdlib.h>

#include <Directory.h>
#include <Path.h>
#include <String.h>
#include <View.h>
#include <Window.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <fs_info.h>

#include "NocturneDrawing.h"
#include "NocturneFormat.h"
#include "VitalsDefs.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"


using namespace Nocturne;


FileSystemsView::FileSystemsView()
	:
	BView("filesystems", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fSelected(-1)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(520, 100));
}


void
FileSystemsView::Refresh()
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
	// the table is as tall as its rows, the room that is left goes to the applications
	float height = kHeaderHeight + kRowHeight * static_cast<float>(fRows.size()) + 8;
	SetExplicitMinSize(BSize(520, height));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, height));
	InvalidateLayout();
	Invalidate();
}


void
FileSystemsView::MouseDown(BPoint where)
{
	int32 index = static_cast<int32>((where.y - kHeaderHeight) / kRowHeight);
	fSelected = where.y >= kHeaderHeight && index < static_cast<int32>(fRows.size())
		? index : -1;
	Invalidate();

	BMessage picked(kMsgVolumeSelected);
	if (fSelected >= 0) {
		picked.AddString("root", fRows[fSelected].directory);
		picked.AddString("name", fRows[fSelected].name);
	}
	Window()->PostMessage(&picked);
}


void
FileSystemsView::Draw(BRect)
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


void
FileSystemsView::_Right(const char* text, float edge, float baseline)
{
	DrawString(text, BPoint(edge - StringWidth(text), baseline));
}
