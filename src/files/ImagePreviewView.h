/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef IMAGE_PREVIEW_VIEW_H
#define IMAGE_PREVIEW_VIEW_H


#include <Bitmap.h>
#include <String.h>
#include <View.h>

#include "FolderListing.h"


// The picture of the file that is selected, as large as the panel allows, with its name, its size
// in pixels and its size on disk below it.
class ImagePreviewView : public BView {
public:
								ImagePreviewView();
	virtual						~ImagePreviewView();

	virtual	void				Draw(BRect updateRect);

			void				SetItem(const FileItem& item);
			void				Clear();

private:
			BBitmap*			fBitmap;
			BString				fName;
			BString				fInfo;
			BString				fProblem;
};


#endif	// IMAGE_PREVIEW_VIEW_H
