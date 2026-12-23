/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PACKAGE_GRID_VIEW_H
#define PACKAGE_GRID_VIEW_H


#include <map>
#include <set>
#include <vector>

#include <String.h>
#include <View.h>


class BBitmap;
class IconArchive;
class PackageCatalog;


// The cards of the packages found, in rows that hold as many cards as the width allows. The
// icons are made when a card is first drawn.
class PackageGridView : public BView {
public:
								PackageGridView();
	virtual						~PackageGridView();

			void				SetSource(const PackageCatalog* catalog,
									const IconArchive* icons,
									const std::set<BString>* installed);
			void				SetResults(const std::vector<int32>& results);
			// Shown in the middle when there is nothing to list.
			void				SetMessage(const char* text);
			// A view that floats over the bottom of the cards, as wide as the grid. It is a child of
			// the grid and not a sibling: the window server gives a click to the first of two views
			// that overlap, which would be the grid.
			void				SetOverlay(BView* overlay);
			// The index of the picked package in the catalog, or -1.
			int32				Selected() const;

	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
			// the overlay is put at the bottom of what is seen again
			void				PlaceOverlay();
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	using BView::ScrollTo;
	virtual	void				ScrollTo(BPoint where);

private:
			int32				_Columns() const;
			float				_CardWidth() const;
			BRect				_CardFrame(int32 slot) const;
			int32				_SlotAt(BPoint where) const;
			int32				_SelectedSlot() const;
			void				_Select(int32 slot);
			void				_Layout();
			BBitmap*			_IconFor(int32 packageIndex);
			void				_ClearIcons();
			void				_DrawCard(int32 slot, BRect frame);

			const PackageCatalog*	fCatalog;
			const IconArchive*	fIcons;
			const std::set<BString>*	fInstalled;
			std::vector<int32>	fResults;
			std::map<int32, BBitmap*>	fIconCache;
			int32				fSelected;
			BView*				fOverlay;
			BString				fMessage;
			// set while the view moves itself, so only the scrolling of the user is told
			bool				fMoving;
};


#endif	// PACKAGE_GRID_VIEW_H
