/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HEADER_VIEW_H
#define HEADER_VIEW_H


#include <String.h>
#include <View.h>


// A number for the tiles and texts, with a comma for the thousands; "-" for a count below zero.
void FormatCount(int32 count, char* buffer, size_t size);


// The top of the window, like the one of Nocturne Updates: the mark and the name of the app at the
// left, and tiles at the right, each with a ring, a number and a label. Browse holds the section,
// one at a time (Featured, All packages, Installed). Show holds switches for the kinds of package
// (applications, libraries and tools, development files, debug information).
class BBitmap;


class HeaderView : public BView {
public:
								HeaderView();
	virtual						~HeaderView();

			void				SetSubtitle(const char* text);
			void				SetCounts(int32 total, const int32* sections, const int32* kinds);
			void				SelectSection(int32 section);
			void				SetKinds(uint32 kinds);

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);

private:
			BRect				_TileFrame(int32 index) const;
			float				_Share(int32 index) const;
			void				_DrawTile(BRect frame, int32 index, rgb_color background,
									rgb_color text, rgb_color accent, rgb_color dim);

			BBitmap*			fIcon;
			BString				fSubtitle;
			int32				fTotal;
			int32				fSections[3];
			int32				fKinds[4];
			int32				fSelected;
			uint32				fShown;
};


#endif	// HEADER_VIEW_H
