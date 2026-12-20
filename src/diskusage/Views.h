/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VIEWS_H
#define VIEWS_H


// The drawn parts of Disk Usage: the list of disks, the ring chart and the list of the
// largest folders. They show what they are given and tell the window what was clicked.

#include <vector>

#include <Bitmap.h>
#include <String.h>
#include <View.h>

#include "Scanner.h"


static const uint32 kMsgDiskChosen = 'Dchs';
static const uint32 kMsgSliceChosen = 'Schs';
static const uint32 kMsgSliceOpened = 'Sopn';
static const uint32 kMsgUp = 'Upp_';


struct Disk {
	dev_t device;
	BString name;
	BString path;
	off_t capacity;
	off_t used;
	BBitmap* icon;
};


// One colored part of a folder: a large child, or all the small ones together.
struct Slice {
	BString name;
	off_t size;
	Node* node;
		// NULL for "Other"
};


BString SizeString(off_t size);
// the largest children of "folder", and "Other" for the rest
void MakeSlices(Node* folder, std::vector<Slice>& slices);


class DisksView : public BView {
public:
								DisksView();
	virtual						~DisksView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			// takes over the icons
			void				SetDisks(const std::vector<Disk>& disks, dev_t current);

private:
			std::vector<Disk>	fDisks;
			dev_t				fCurrent;
};


class RingView : public BView {
public:
								RingView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			void				SetFolder(Node* folder, int32 selected);
			// while a disk is read there is no folder, only these two lines
			void				SetScanning(const char* title, const char* detail);

private:
			BPoint				_Point(float turn, float radius) const;
			void				_Sector(float from, float to, float inner, float outer,
									rgb_color color);
			int32				_SliceAt(BPoint where) const;
			void				_Center(const char* text, float y, float size, rgb_color color);

			Node*				fFolder;
			std::vector<Slice>	fSlices;
			int32				fSelected;
			BString				fTitle;
			BString				fDetail;
			BPoint				fMiddle;
			float				fRadius;
};


class LargestView : public BView {
public:
								LargestView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			void				SetFolder(Node* folder, int32 selected);

private:
			std::vector<Slice>	fSlices;
			BString				fTitle;
			int32				fSelected;
};


#endif	// VIEWS_H
