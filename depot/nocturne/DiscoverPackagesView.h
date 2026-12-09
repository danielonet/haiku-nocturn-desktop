/*
 * Copyright 2026, Nocturne. All rights reserved.
 * Distributed under the terms of the MIT License.
 *
 * The sorting and the bookkeeping of the package list come from
 * StackedFeaturedPackagesView in FeaturedPackagesView.cpp, by Stephan Aßmus
 * and Andrew Lindesay.
 */
#ifndef DISCOVER_PACKAGES_VIEW_H
#define DISCOVER_PACKAGES_VIEW_H


#include <vector>

#include <View.h>

#include "Model.h"
#include "PackageInfo.h"
#include "PackageInfoListener.h"


// The Discover view: the first featured package as a large hero, the others as cards in a grid.
// It has the same methods as the list it replaces, so FeaturedPackagesView only changes the type.
class DiscoverPackagesView : public BView {
public:
								DiscoverPackagesView(Model& model);
	virtual						~DiscoverPackagesView();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				KeyDown(const char* bytes, int32 numBytes);
	virtual	void				MessageReceived(BMessage* message);
	virtual	void				MouseDown(BPoint where);
	virtual	BSize				PreferredSize();

			void				RetainPackages(const std::vector<PackageInfoRef>& packages);
			void				AddRemovePackages(const std::vector<PackageInfoRef>& addedPackages,
									const std::vector<PackageInfoRef>& removedPackages);
			void				Clear();
			bool				IsEmpty() const;

			void				SelectPackage(const PackageInfoRef& package);
			float				TopOfPackage(const PackageInfoRef& package);
			void				HandlePackagesChanged(
									const std::vector<PackageInfoChangeEvent>& events);

private:
	static	bool				_IsPackageBefore(const PackageInfoRef& packageA,
									const PackageInfoRef& packageB);

			int32				_IndexOfPackage(const PackageInfoRef& package) const;
			int32				_IndexOfPoint(BPoint where) const;
			BRect				_RectOfIndex(int32 index) const;
			void				_SelectIndex(int32 index);
			void				_MessageSelectIndex(int32 index) const;
			void				_InvalidateFromIndex(int32 index);
			void				_EnsureIndexVisible(int32 index);
			void				_UpdateMetrics();

			void				_DrawHero(BRect rect, const PackageInfoRef& package, bool selected);
			void				_DrawCard(BRect rect, const PackageInfoRef& package, bool selected);
			void				_DrawIcon(BRect rect, const PackageInfoRef& package);
			void				_DrawText(const BString& text, BPoint where, float width,
									const BFont& font, rgb_color color);

private:
			Model&				fModel;
			std::vector<PackageInfoRef>
								fPackages;
			int32				fSelectedIndex;
			BFont				fTitleFont;
			BFont				fHeroFont;
			BFont				fSmallFont;
			// laid out from the width of the view
			float				fHeroHeight;
			float				fCardWidth;
			float				fCardHeight;
			int32				fColumns;
			float				fContentHeight;
};


#endif	// DISCOVER_PACKAGES_VIEW_H
