/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SONG_ITEM_H
#define SONG_ITEM_H


#include <ListItem.h>
#include <SupportDefs.h>
#include <View.h>

#include "PlayerLibrary.h"


class SongItem : public BListItem {
public:
	SongItem(const Track* track, int32 index, int32 row);
	int32 TrackIndex() const;
	virtual void DrawItem(BView* owner, BRect frame, bool complete);
	virtual void Update(BView* owner, const BFont* font);

private:
	const Track* fTrack;
	int32 fIndex;
	int32 fRow;
};


#endif	// SONG_ITEM_H
