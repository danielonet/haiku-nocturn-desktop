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
// a click on a part of the ring or a row of the list: "index" for NodeAt() of "source"
static const uint32 kMsgNodeChosen = 'Nchs';
static const uint32 kMsgNodeOpened = 'Nopn';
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
// 3668450304 as "3,668,450,304"
BString Grouped(off_t number);
rgb_color Blend(rgb_color from, rgb_color to, float amount);
// the icon Tracker shows for the entry; NULL when there is none. The caller deletes it.
BBitmap* NodeIcon(const Node* node, int32 size);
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
			// the item shown under the disks; NULL for none
			void				SetInspected(const Node* node);

private:
			std::vector<Disk>	fDisks;
			dev_t				fCurrent;
			BString				fName;
			BString				fPath;
			BBitmap*			fIcon;
};


class RingView : public BView {
public:
								RingView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			void				SetFolder(Node* folder, const Node* selected);
			// while a disk is read there is no folder, only these two lines
			void				SetScanning(const char* title, const char* detail);
			Node*				NodeAt(int32 index) const;

private:
			// a part of the chart, as turns of the circle and distances from its middle
			struct Part {
				float			from;
				float			to;
				float			inner;
				float			outer;
				Node*			node;
					// NULL for "Other"
				rgb_color		color;
				int32			level;
			};

			void				_AddParts(Node* node, float from, int32 level, rgb_color color);
			BPoint				_Point(float turn, float radius) const;
			void				_Sector(const Part& part, float grow, rgb_color color,
									bool outline);
			int32				_PartAt(BPoint where) const;
			void				_Center(const char* text, float y, float size, rgb_color color);

			Node*				fFolder;
			const Node*			fSelected;
			std::vector<Part>	fParts;
			BString				fTitle;
			BString				fDetail;
			BPoint				fMiddle;
			float				fRadius;
};


class LargestView : public BView {
public:
								LargestView();
	virtual						~LargestView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			void				SetFolder(Node* folder, const Node* selected);
			Node*				NodeAt(int32 index) const;

private:
			void				_DeleteIcons();

			std::vector<Slice>	fSlices;
			std::vector<BBitmap*> fIcons;
			BString				fTitle;
			const Node*			fSelected;
};


#endif	// VIEWS_H
