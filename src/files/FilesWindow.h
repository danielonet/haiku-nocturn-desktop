/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FILES_WINDOW_H
#define FILES_WINDOW_H


#include <vector>

#include <Entry.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <ScrollView.h>
#include <String.h>
#include <Window.h>

#include "FolderView.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "PathBarView.h"
#include "PlacesView.h"
#include "PreviewView.h"
#include "StatusBarView.h"


// One window of Nocturne Files: a folder with its places, trail and status line.
class FilesWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "FilesWindow")
								FilesWindow(const char* path, const char* select = NULL);
	virtual						~FilesWindow();

	virtual	bool				QuitRequested();
	virtual	void				WindowActivated(bool active);
	virtual	void				MessageReceived(BMessage* message);

private:
			status_t			_GoTo(const char* path, bool record = true);
			void				_Step(int32 direction);
			void				_Open(BMessage* message);
			void				_Trash();
			void				_Drop(BMessage* message);
			void				_Rename(BMessage* message);
			void				_NewFolder(BMessage* message);
			void				_AskName(const char* title, const char* initial, uint32 what);
			void				_ScheduleReload();
			void				_SetMode(FolderView::ViewMode mode);
			void				_UpdatePreview();
			void				_UpdateState();
			void				_Alert(const char* text);
			BMenuBar*			_BuildMenus();
			BMenuItem*			_Item(const char* label, uint32 what, char shortcut = 0,
									uint32 modifiers = 0);

			Nocturne::Settings	fSettings;
			BString				fCurrent;
			std::vector<BString>	fHistory;
			int32				fHistoryIndex;
			node_ref			fWatched;
			bool				fWatching;
			BMessageRunner*		fReloadRunner;
			entry_ref			fRenaming;
			PathBarView*		fToolbar;
			PlacesView*			fPlaces;
			FolderView*			fFolderView;
			BScrollView*		fScroll;
			PreviewView*		fPreview;
			bool				fPreviewGrewWindow;
			StatusBarView*		fStatus;
			BMenuItem*			fBackItem;
			BMenuItem*			fForwardItem;
			BMenuItem*			fUpItem;
			BMenuItem*			fOpenItem;
			BMenuItem*			fRenameItem;
			BMenuItem*			fTrashItem;
			BMenuItem*			fIconItem;
			BMenuItem*			fListItem;
			BMenuItem*			fHiddenItem;
};


#endif	// FILES_WINDOW_H
