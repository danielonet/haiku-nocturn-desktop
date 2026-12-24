/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LAUNCHER_WINDOW_H
#define LAUNCHER_WINDOW_H


#include <Bitmap.h>
#include <MessageRunner.h>
#include <OS.h>
#include <ObjectList.h>
#include <Query.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "FolderView.h"
#include "InputView.h"
#include "LauncherDefs.h"
#include "NocturneApps.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "ResultView.h"


class LauncherWindow : public BWindow {
public:
	LauncherWindow();

	virtual bool QuitRequested();
	NOCTURNE_GUARDED_DISPATCH_TO(_Dispatch, "LauncherWindow")
	void _Dispatch(BMessage* message, BHandler* handler);
	virtual void MessageReceived(BMessage* message);
	virtual void WindowActivated(bool active);
	void Toggle();
	void QueryChanged();
	void FoldersChanged();
	status_t RenameFolder(int32 group, const char* name);
	// Shows the folder of a group in Nocturne Files and closes the launcher.
	void OpenFolder(int32 group);
	// Shaping the folders: each is saved at once. CreateFolder() returns the new group.
	int32 CreateFolder();
	void SetFolderIcon(int32 group, const char* icon);
	void MoveFolder(int32 group, int32 position);
	void DeleteFolder(int32 group);
	void MoveApp(const Nocturne::AppEntry* app, int32 group);
	void AddItems(int32 group, BMessage* refs);
	void FocusInput();

	void Close();
	// the blurred copy of the desktop behind the window, see GlassPanel.h
	const BBitmap* Backdrop() const;

	Nocturne::Settings fSettings;

private:
	void _TextChanged();
	void _StartSearch();
	void _SearchDone(BMessage* message);
	void _ShowResults();
	void _ClearResults();
	void _StartCatalogScan();
	bool _FoldersWanted() const;
	bool _EmptyQuery() const;
	void _SetVisible(BView* view, bool& shown, bool visible);

	InputView* fInput;
	FolderView* fFolders;
	ResultView* fResults;

	BObjectList<Result, true> fResultList;
	BQuery* fLiveQuery[kGroupCount];
	BMessageRunner* fSearchTimer;
	bool fSearching;
	bool fSearchWanted;
	int32 fLatestGeneration;
	// bumped on every change of the text; the search thread reads it to give up early
	Nocturne::AppCatalog* fCatalog;
	bool fScanning;
	bigtime_t fScanTime;
	bigtime_t fShownTime;
	BBitmap* fBackdrop;
	bool fResultsShown;
	bool fFoldersShown;
};


#endif	// LAUNCHER_WINDOW_H
