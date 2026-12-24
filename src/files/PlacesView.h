/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLACES_VIEW_H
#define PLACES_VIEW_H


#include <vector>

#include <Bitmap.h>
#include <String.h>
#include <View.h>

#include "NocturneLog.h"


// The side bar: the disks, then the places a person goes to most. It tells the window where to
// go with a kMsgGoTo message.
class PlacesView : public BView {
public:
								PlacesView();
	virtual						~PlacesView();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MessageReceived(BMessage* message);

			void				Rebuild();
			void				SetCurrent(const char* path);

	static	void				AddBookmark(const char* path);
	static	void				RemoveBookmark(const char* path);

private:
	struct Place {
		BString		title;
		BString		path;
		BBitmap*	icon;
		bool		isSection;
		bool		isBookmark;		// added by the person, so it can be removed
		bool		isRecent;
		bool		isFolded;		// the section of the recent items, with its triangle
	};

			void				_Add(const char* title, const char* path, BBitmap* icon,
									bool isBookmark);
			void				_AddSection(const char* title);
			void				_AddVolumes();
			void				_AddRecent();
			void				_ScrollInRange(float top);
			float				_ContentHeight() const;
			void				_AddPlaces();
			BBitmap*			_FolderIcon(const char* path);
			void				_Clear();
			int32				_IndexAt(BPoint where) const;
			BRect				_RowFrame(int32 index) const;
			int32				_CurrentIndex() const;

			std::vector<Place>	fPlaces;
			BString				fCurrent;
			bool				fRecentOpen;	// always closed when a window opens
};


#endif	// PLACES_VIEW_H
