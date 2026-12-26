/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DETAIL_STRIP_H
#define DETAIL_STRIP_H


#include <set>

#include <String.h>
#include <View.h>


class BBitmap;
class BButton;
class BFont;
class BScrollView;
class BTextView;
class IconArchive;
struct DepotPackage;
class PackageCatalog;


// The strip over the bottom of the cards (it floats over the grid, it takes no room of its
// own): the picked package with its icon, summary and description, and a list of what is known
// of it: package name, version, size, date, category, type and whether it is
// installed, with its rating.
// What the strip takes of the bottom of the grid when it is open or folded.
static const float kDetailOpenHeight = 156;
static const float kDetailFoldedHeight = 46;


class DetailStrip : public BView {
public:
								DetailStrip(BRect frame);
	virtual						~DetailStrip();

			void				SetSource(const PackageCatalog* catalog, const IconArchive* icons,
									const std::set<BString>* installed);
			// index into the catalog, or -1 for nothing
			void				Show(int32 packageIndex);
			int32				PackageIndex() const;
			// the Install button is off while a package is being installed, and the Details
			// button is on
			void				SetBusy(bool busy, bool removing = false);
			void				UpdateInstallButton();
			// the height of the strip as it is now, folded or open
			float				Height() const;
			// Folded, the strip is one slim line with the name, the summary and the button.
			void				SetFolded(bool folded);

	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);

private:
			void				_PlaceChildren();
			float				_TextRight() const;
			// the left edge of the buttons
			float				_ButtonsLeft() const;
			void				_DrawFolded(const DepotPackage& package, rgb_color text,
									rgb_color dim);
			void				_DrawFact(BPoint at, const char* label, const char* value,
									rgb_color dim, rgb_color text, const BFont& font);

			const PackageCatalog*	fCatalog;
			const IconArchive*	fIcons;
			const std::set<BString>*	fInstalled;
			int32				fPackage;
			BBitmap*			fIcon;
			bool				fFolded;
			bool				fBusy;
			bool				fRemoving;
			BButton*			fInstall;
			BButton*			fDetails;
			BTextView*			fDescription;
			BScrollView*		fDescriptionScroll;
};


#endif	// DETAIL_STRIP_H
