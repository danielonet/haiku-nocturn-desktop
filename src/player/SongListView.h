/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SONG_LIST_VIEW_H
#define SONG_LIST_VIEW_H


#include <ListView.h>
#include <SupportDefs.h>


class SongListView : public BListView {
public:
	SongListView();
	void SetCurrent(int32 track, bool playing);
	int32 CurrentTrack() const;
	bool IsPlaying() const;
	virtual void Draw(BRect updateRect);

private:
	int32 fCurrent;
	bool fPlaying;
};


#endif	// SONG_LIST_VIEW_H
