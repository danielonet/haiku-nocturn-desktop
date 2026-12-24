/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef AUDIO_PREVIEW_VIEW_H
#define AUDIO_PREVIEW_VIEW_H


#include <MessageRunner.h>
#include <StringView.h>
#include <View.h>

#include "FolderListing.h"
#include "NocturneSettings.h"
#include "PlayerEngine.h"
#include "SliderView.h"
#include "TransportButton.h"
#include "VuMeterView.h"


// Nocturne Player in small: one sound, with the gauges of the Player, a bar to move through the
// sound, a play button and the volume. It uses the engine and the views of the Player.
// The sound is loaded and waits for the play button.
class AudioPreviewView : public BView {
public:
								AudioPreviewView();
	virtual						~AudioPreviewView();

	virtual	void				Draw(BRect updateRect);
	virtual	void				MessageReceived(BMessage* message);

			void				SetItem(const FileItem& item);
			void				Clear();
	// The messages of the play button and the bars arrive at the window: it passes them here.
			bool				HandleMessage(BMessage* message);

private:
			void				_Toggle();
			void				_Tick();
			void				_MoveMeters();
			void				_Ended();

			Nocturne::Settings	fSettings;
			PlayerEngine		fEngine;
			BStringView*		fTitle;
			BStringView*		fInfo;
			VuMeterView*		fMeterLeft;
			VuMeterView*		fMeterRight;
			SliderView*			fSeekBar;
			BStringView*		fPosition;
			BStringView*		fRemaining;
			TransportButton*	fPlay;
			SliderView*			fVolumeBar;
			BMessageRunner*		fTickRunner;
			BMessageRunner*		fMeterRunner;
};


#endif	// AUDIO_PREVIEW_VIEW_H
