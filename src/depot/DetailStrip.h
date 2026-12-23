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
class PackageCatalog;


// The strip under the cards: the picked package with its icon, summary and description, and a list
// of what is known of it: package name, version, size, date, category, type and whether it is
// installed, with its rating.
class DetailStrip : public BView {
public:
								DetailStrip();
	virtual						~DetailStrip();

			void				SetSource(const PackageCatalog* catalog, const IconArchive* icons,
									const std::set<BString>* installed);
			// index into the catalog, or -1 for nothing
			void				Show(int32 packageIndex);
			int32				PackageIndex() const;
			// the Install button is off while a package is being installed
			void				SetBusy(bool busy, bool removing = false);
			void				UpdateInstallButton();

	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
	virtual	void				Draw(BRect updateRect);

private:
			void				_PlaceChildren();
			float				_TextRight() const;
			void				_DrawFact(BPoint at, const char* label, const char* value,
									rgb_color dim, rgb_color text, const BFont& font);

			const PackageCatalog*	fCatalog;
			const IconArchive*	fIcons;
			const std::set<BString>*	fInstalled;
			int32				fPackage;
			BBitmap*			fIcon;
			bool				fBusy;
			bool				fRemoving;
			BButton*			fInstall;
			BTextView*			fDescription;
			BScrollView*		fDescriptionScroll;
};


#endif	// DETAIL_STRIP_H
