/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SongItem.h"

#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <ListItem.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "NocturneDrawing.h"
#include "SongListView.h"


using namespace Nocturne;


SongItem::SongItem(const Track* track, int32 index, int32 row)
	:
	BListItem(),
	fTrack(track),
	fIndex(index),
	fRow(row)
{
}


int32
SongItem::TrackIndex() const
{
	return fIndex;
}


void
SongItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	SongListView* list = static_cast<SongListView*>(owner);
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	rgb_color dim = MixColor(text, panel, 40);
	bool current = list->CurrentTrack() == fIndex;

	if (IsSelected())
		owner->SetLowColor(MixColor(panel, text, 10));
	else
		owner->SetLowColor(panel);
	owner->FillRect(frame, B_SOLID_LOW);

	font_height height;
	owner->GetFontHeight(&height);
	float baseline = frame.top + (frame.Height() - (height.ascent + height.descent)) / 2
		+ height.ascent;

	// the number, or three bars while this song plays
	if (current) {
		owner->SetHighColor(accent);
		for (int32 i = 0; i < 3; i++) {
			float bar = list->IsPlaying() ? 4 + ((fRow + i * 3) % 5) * 2 : 5;
			float left = frame.left + 10 + i * 4;
			owner->FillRect(BRect(left, frame.top + 15 - bar / 2 + 4, left + 2,
				frame.top + 19 + bar / 2));
		}
	} else {
		BString number;
		number << fRow + 1;
		owner->SetHighColor(dim);
		owner->DrawString(number, BPoint(frame.left + 30 - owner->StringWidth(number),
			baseline));
	}

	float durationWidth = 52;
	float artistLeft = frame.right - durationWidth - 190;
	BString title(fTrack->title);
	owner->TruncateString(&title, B_TRUNCATE_END, artistLeft - (frame.left + 44) - 8);
	owner->SetHighColor(text);
	owner->DrawString(title, BPoint(frame.left + 44, baseline));

	BString artist(fTrack->artist);
	owner->TruncateString(&artist, B_TRUNCATE_END, 180);
	owner->SetHighColor(dim);
	owner->DrawString(artist, BPoint(artistLeft, baseline));

	if (fTrack->duration > 0) {
		BString duration = FormatTime(fTrack->duration);
		owner->DrawString(duration, BPoint(frame.right - 12 - owner->StringWidth(duration),
			baseline));
	}
}


void
SongItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	SetHeight(30);
}
