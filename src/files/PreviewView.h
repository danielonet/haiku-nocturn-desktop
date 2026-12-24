/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PREVIEW_VIEW_H
#define PREVIEW_VIEW_H


#include <CardLayout.h>
#include <View.h>

#include "AudioPreviewView.h"
#include "FolderListing.h"
#include "ImagePreviewView.h"


// The panel on the right side of a Files window. It shows a picture for the picture that is
// selected and a small player for the sound that is selected, and it is hidden for everything
// else.
class PreviewView : public BView {
public:
								PreviewView();

	// Whether the panel has something to show for this file.
	static	bool				Wants(const FileItem& item);

			void				SetItem(const FileItem& item);
			void				Clear();
	// The messages of the player's buttons arrive at the window: it passes them here.
			bool				HandleMessage(BMessage* message);

private:
			BCardLayout*		fCards;
			ImagePreviewView*	fPicture;
			AudioPreviewView*	fSound;
};


#endif	// PREVIEW_VIEW_H
