/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_WINDOW_H
#define DEPOT_WINDOW_H


#include <set>
#include <vector>

#include <Menu.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include "DetailStrip.h"
#include "HeaderView.h"
#include "IconArchive.h"
#include "InstallProgress.h"
#include "NocturneLog.h"
#include "PackageCatalog.h"
#include "PackageFilter.h"
#include "PackageGridView.h"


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
			void				_UpdateCounts();
			void				_ToggleKind(int32 kind);
			void				_Installed(BMessage* message);
			void				_Change(const char* name, bool remove);
			void				_InstallLine(BMessage* message);
			void				_ShowDetails();
			void				_BuildRepositoriesMenu();
			void				_LaunchApplication(const char* signature, const char* fallback);

			HeaderView*			fHeader;
			PackageGridView*	fGrid;
			BScrollView*		fScroll;
			DetailStrip*		fDetail;
			BTextControl*		fSearch;
			BMenuField*			fCategoryField;
			BMenuBar*			fMenuBar;
			BMenu*				fRepositoriesMenu;
			BMenuItem*			fRefreshItem;
			BMenuItem*			fRefreshRepositoriesItem;
			BMenuItem*			fKindItems[4];
			BMenuItem*			fNativeItem;
			BStringView*		fStatus;

			PackageCatalog*		fCatalog;
			IconArchive*		fIcons;
			std::set<BString>*	fInstalled;
			std::vector<int32>	fResults;
			PackageQuery		fQuery;
			bool				fLoading;
			bool				fRefreshingRepositories;
			bool				fInstalling;
			// what the install that runs or ran last has done, for the Details window
			InstallProgress		fProgress;
			std::vector<BString> fFiles;
			BMessenger			fDetailsWindow;
};


#endif	// DEPOT_WINDOW_H
