/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PreviewView.h"

#include <string.h>

#include "FilesDefs.h"


enum {
	kCardPicture,
	kCardSound
};


PreviewView::PreviewView()
	:
	BView("preview", 0)
{
	fCards = new BCardLayout();
	SetLayout(fCards);
	fPicture = new ImagePreviewView();
	fSound = new AudioPreviewView();
	fCards->AddView(fPicture);
	fCards->AddView(fSound);
	SetExplicitMinSize(BSize(kPreviewWidth, 0));
	SetExplicitMaxSize(BSize(kPreviewWidth, B_SIZE_UNLIMITED));
	SetExplicitPreferredSize(BSize(kPreviewWidth, 200));
}


/*static*/ bool
PreviewView::Wants(const FileItem& item)
{
	return !item.isDirectory
		&& (strncmp(item.type.String(), "image/", 6) == 0
			|| strncmp(item.type.String(), "audio/", 6) == 0);
}


void
PreviewView::SetItem(const FileItem& item)
{
	if (strncmp(item.type.String(), "audio/", 6) == 0) {
		fPicture->Clear();
		fSound->SetItem(item);
		fCards->SetVisibleItem(kCardSound);
	} else {
		fSound->Clear();
		fPicture->SetItem(item);
		fCards->SetVisibleItem(kCardPicture);
	}
}


void
PreviewView::Clear()
{
	fPicture->Clear();
	fSound->Clear();
}


bool
PreviewView::HandleMessage(BMessage* message)
{
	return fSound->HandleMessage(message);
}
