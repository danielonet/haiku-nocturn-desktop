/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_WINDOW_H
#define DEPOT_WINDOW_H


#include <set>
#include <vector>

#include <Button.h>
#include <MenuField.h>
#include <Message.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include "DetailStrip.h"
#include "IconArchive.h"
#include "NocturneLog.h"
#include "PackageCatalog.h"
#include "PackageFilter.h"
#include "PackageGridView.h"
#include "SidebarView.h"


class DepotWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DepotWindow")
								DepotWindow();
	virtual						~DepotWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Load(bool force);
			void				_Loaded(BMessage* message);
			void				_Refilter();

			SidebarView*		fSidebar;
			PackageGridView*	fGrid;
			BScrollView*		fScroll;
			DetailStrip*		fDetail;
			BTextControl*		fSearch;
			BMenuField*			fCategoryField;
			BButton*			fRefresh;
			BStringView*		fStatus;

			PackageCatalog*		fCatalog;
			IconArchive*		fIcons;
			std::set<BString>*	fInstalled;
			std::vector<int32>	fResults;
			PackageQuery		fQuery;
			bool				fLoading;
};


#endif	// DEPOT_WINDOW_H
