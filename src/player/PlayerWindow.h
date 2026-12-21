/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_WINDOW_H
#define PLAYER_WINDOW_H


#include <vector>

#include <Button.h>
#include <Message.h>
#include <MessageRunner.h>
#include <String.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <Window.h>

#include "CoverView.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "PlayerDefs.h"
#include "PlayerEngine.h"
#include "PlayerLibrary.h"
#include "SliderView.h"
#include "SongListView.h"
#include "TabStrip.h"
#include "TransportButton.h"
#include "VuMeterView.h"


class PlayerWindow : public BWindow {
public:
	PlayerWindow();
	virtual ~PlayerWindow();
	virtual bool QuitRequested();
	NOCTURNE_GUARDED_DISPATCH_TO(_Dispatch, "PlayerWindow")

	void _Dispatch(BMessage* message, BHandler* handler);
	virtual void MessageReceived(BMessage* message);

private:
	void _Scanned(BMessage* message);
	void _ClearList();
	// Fills the list for the open tab, the filter and the search box.
	void _Refresh();
	// The button that takes the album or artist filter away shows only while there is one.
	void _ShowFilter();
	// A double click on a song plays it; on an album or an artist it lists its songs.
	void _Invoke(int32 row);
	void _PlayRow(int32 row);
	void _PlayFile(const char* path);
	void _Start(int32 index);
	// Asks for the cover of a song on a thread of its own; the answer comes as kMsgCover.
	void _RequestCover(const Track& track);
	void _CoverFound(BMessage* message);
	void _Toggle();
	void _Previous();
	// The next song of the queue, or a stop at its end.
	void _Advance();
	void _MoveMeters();
	void _Tick();

	Nocturne::Settings fSettings;
	PlayerEngine fEngine;
	TabStrip* fTabs;
	BButton* fClearFilter;
	BTextControl* fSearch;
	SongListView* fSongs;
	CoverView* fCover;
	BStringView* fNowPlaying;
	BStringView* fTitle;
	BStringView* fArtist;
	BStringView* fAlbum;
	BStringView* fInfo;
	VuMeterView* fMeterLeft;
	VuMeterView* fMeterRight;
	TransportButton* fPrevious;
	TransportButton* fPlay;
	TransportButton* fNext;
	SliderView* fVolumeBar;
	SliderView* fSeekBar;
	BStringView* fPosition;
	BStringView* fRemaining;
	std::vector<Track> fTracks;
	std::vector<int32> fShown;
	std::vector<int32> fQueue;
	std::vector<BString> fPending;
	std::vector<BString> fMissed;
	ListTab fTab;
	GroupKind fFilterKind;
	BString fFilterName;
	bool fHasFilter;
	int32 fQueuePosition;
	int32 fCurrent;
	int32 fCoverToken;
	BMessageRunner* fRunner;
	BMessageRunner* fMeterRunner;
	bool fScanned;
	bool fCoversOnline;
	float fVolumeFraction;
};


#endif	// PLAYER_WINDOW_H
