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
class IconArchive;
class PackageCatalog;


// The strip under the cards: the picked package with its icon, summary, version, size, category
// and rating.
class DetailStrip : public BView {
public:
								DetailStrip();
	virtual						~DetailStrip();

			void				SetSource(const PackageCatalog* catalog, const IconArchive* icons,
									const std::set<BString>* installed);
			// index into the catalog, or -1 for nothing
			void				Show(int32 packageIndex);

	virtual	void				AttachedToWindow();
	virtual	void				FrameResized(float width, float height);
	virtual	void				Draw(BRect updateRect);

private:
			void				_PlaceButton();

			const PackageCatalog*	fCatalog;
			const IconArchive*	fIcons;
			const std::set<BString>*	fInstalled;
			int32				fPackage;
			BBitmap*			fIcon;
			BButton*			fInstall;
};


#endif	// DETAIL_STRIP_H
