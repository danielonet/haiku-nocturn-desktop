/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SongListView.h"

#include <InterfaceDefs.h>
#include <ListView.h>
#include <SupportDefs.h>

#include "NocturneDrawing.h"


using namespace Nocturne;


SongListView::SongListView()
	:
	BListView("songs", B_SINGLE_SELECTION_LIST),
	fCurrent(-1),
	fPlaying(false)
{
}


void
SongListView::SetCurrent(int32 track, bool playing)
{
	fCurrent = track;
	fPlaying = playing;
	Invalidate();
}


int32
SongListView::CurrentTrack() const
{
	return fCurrent;
}


bool
SongListView::IsPlaying() const
{
	return fPlaying;
}


void
SongListView::Draw(BRect updateRect)
{
	BListView::Draw(updateRect);
	if (CountItems() > 0)
		return;
	SetHighColor(MixColor(ui_color(B_PANEL_TEXT_COLOR), ui_color(B_PANEL_BACKGROUND_COLOR), 40));
	const char* text = "No music found. Put music files in your Music folder.";
	SetFont(be_plain_font);
	DrawString(text, BPoint(16, 28));
}
