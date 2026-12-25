/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherWindow.h"

#include <stdlib.h>

#include <Bitmap.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <OS.h>
#include <Roster.h>
#include <Screen.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "BackView.h"
#include "GlassPanel.h"
#include "NocturneOpen.h"
#include "ScanJob.h"
#include "SearchJob.h"


bool
LauncherWindow::QuitRequested()
{
	Hide();
	return false;
}


void
LauncherWindow::Close()
{
	Hide();
}


const BBitmap*
LauncherWindow::Backdrop() const
{
	return fBackdrop;
}


LauncherWindow::LauncherWindow()
	:
	BWindow(BRect(0, 0, kWidth - 1, 200), "Nocturne Launcher", B_NO_BORDER_WINDOW_LOOK,
		B_FLOATING_ALL_WINDOW_FEEL, B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS,
		B_ALL_WORKSPACES),
	fSettings("launcher"),
	fResultList(20),
	fSearchTimer(NULL),
	fSearching(false),
	fSearchWanted(false),
	fLatestGeneration(0),
	fCatalog(NULL),
	fScanning(false),
	fScanTime(0),
	fShownTime(0),
	fBackdrop(NULL),
	fResultsShown(true),
	fFoldersShown(true)
{
	fSettings.Load();
	for (int32 i = 0; i < kGroupCount; i++)
		fLiveQuery[i] = NULL;

	BView* back = new BackView(Bounds(), this);
	AddChild(back);

	fInput = new InputView(BRect(56, 4 + 18, kWidth - 24, 4 + 18 + 30), this);
	back->AddChild(fInput);

	fFolders = new FolderView(this);
	fFolders->MoveTo(0, 4 + kInputHeight);
	back->AddChild(fFolders);

	fResults = new ResultView(this);
	fResults->MoveTo(0, 4 + kInputHeight);
	back->AddChild(fResults);

	CenterOnScreen();
	MoveTo(Frame().left, 120);
	_StartCatalogScan();
}


void
LauncherWindow::Toggle()
{
	if (IsHidden()) {
		fSettings.Load();
		fInput->SetText("");
		_ClearResults();
		fFolders->Reset();
		if (system_time() - fScanTime > kCatalogMaxAge)
			_StartCatalogScan();
		_ShowResults();
		CenterOnScreen();
		MoveTo(Frame().left, 120);
		// the window is hidden, so the screen behind it can be copied; the pause lets the
		// windows behind it paint again after the last time it was hidden
		snooze(80000);
		delete fBackdrop;
		fBackdrop = CaptureGlassBackdrop(Frame(), kWidth, 720);
		fShownTime = system_time();
		Show();
		Activate();
		fInput->MakeFocus(true);
	} else
		Hide();
}


void
LauncherWindow::WindowActivated(bool active)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "activated %d hidden %d\n", active, IsHidden());
	if (active || IsHidden())
		return;
	// Some machines send a deactivation while the window is still being shown, which would hide
	// it again at once. Ask for the focus back instead of hiding in that first moment.
	if (system_time() - fShownTime < kShowGraceTime)
		Activate();
	else
		Hide();
}


void
LauncherWindow::_Dispatch(BMessage* message, BHandler* handler)
{
	if (getenv("NOCTURNE_DEBUG"))
		fprintf(stderr, "msg %.4s\n", reinterpret_cast<char*>(&message->what));
	if (message->what == B_KEY_DOWN) {
		const char* bytes;
		if (message->FindString("bytes", &bytes) == B_OK) {
			// with nothing typed the arrow keys move over the folders; typed text goes to the
			// results, and the folders stay for the mouse
			bool folders = _FoldersWanted() && _EmptyQuery();
			if (fFolders->IsEditing()) {
				// the name of a folder is being typed
				if (bytes[0] == B_ESCAPE)
					fFolders->CancelRename();
				else if (bytes[0] == B_ENTER)
					fFolders->CommitRename();
				else
					BWindow::DispatchMessage(message, handler);
				return;
			}
			switch (bytes[0]) {
			case B_FUNCTION_KEY:
			{
				int32 key = 0;
				if (folders && message->FindInt32("key", &key) == B_OK && key == B_F2_KEY)
					fFolders->BeginRename();
				return;
			}
			case B_ESCAPE:
				Hide();
				return;
			case B_DOWN_ARROW:
				if (folders)
					fFolders->Move(0, 1);
				else
					fResults->Move(1);
				return;
			case B_UP_ARROW:
				if (folders)
					fFolders->Move(0, -1);
				else
					fResults->Move(-1);
				return;
			case B_LEFT_ARROW:
				if (folders) {
					fFolders->Move(-1, 0);
					return;
				}
				break;
			case B_RIGHT_ARROW:
				if (folders) {
					fFolders->Move(1, 0);
					return;
				}
				break;
			case B_TAB:
				fResults->SelectNextGroup();
				return;
			case B_ENTER:
				if (folders)
					fFolders->OpenSelected();
				else
					fResults->OpenSelected();
				return;
			}
		}
	}
	BWindow::DispatchMessage(message, handler);
}


void
LauncherWindow::QueryChanged()
{
	PostMessage(kMsgQueryChanged);
}


void
LauncherWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
	case kMsgQueryChanged:
		_TextChanged();
		break;
	case kMsgStartSearch:
	case kMsgQueryUpdate:
		_StartSearch();
		break;
	case kMsgSearchDone:
		_SearchDone(message);
		break;
	case kMsgCatalogReady:
	{
		Nocturne::AppCatalog* catalog = NULL;
		if (message->FindPointer("catalog", reinterpret_cast<void**>(&catalog)) != B_OK)
			break;
		fScanning = false;
		fFolders->SetCatalog(catalog);
		delete fCatalog;
		fCatalog = catalog;
		_ShowResults();
		break;
	}
	case B_QUERY_UPDATE:
		// a file matching a live query was created or removed
		PostMessage(kMsgQueryUpdate);
		break;
	default:
		BWindow::MessageReceived(message);
	}
}


void
LauncherWindow::_ClearResults()
{
	fResultList.MakeEmpty();
	for (int32 i = 0; i < kGroupCount; i++) {
		delete fLiveQuery[i];
		fLiveQuery[i] = NULL;
	}
}


void
LauncherWindow::_TextChanged()
{
	BString text = fInput->Text();
	atomic_add(&fLatestGeneration, 1);
	delete fSearchTimer;
	fSearchTimer = NULL;
	fFolders->SetQuery(text.String());

	// a single letter matches most of the disk: never search for it
	if (text.CountChars() < kMinQueryLength) {
		fResults->SetSearching(false);
		_ClearResults();
		_ShowResults();
		return;
	}

	fResults->SetSearching(true);

	bigtime_t delay = text.CountChars() == kMinQueryLength ? kShortQueryDelay : kQueryDelay;
	fSearchTimer = new BMessageRunner(BMessenger(this), new BMessage(kMsgStartSearch), delay, 1);
}


void
LauncherWindow::_ShowResults()
{
	BString text = fInput->Text();
	float footerHeight = fSettings.GetBool("footer", true) ? kFooterHeight : 0;

	float top = 4 + kInputHeight;
	float foldersHeight = 0;
	if (_FoldersWanted() && fFolders->HasContent()) {
		fFolders->SetMaxHeight(BScreen().Frame().Height() - 120 - top - footerHeight - 80);
		foldersHeight = fFolders->PreferredHeight();
	}

	// the window stays on the screen: results that do not fit are left out
	fResults->SetMaxHeight(
		BScreen().Frame().Height() - 120 - top - foldersHeight - footerHeight - 80);
	fResults->SetResults(fResultList, text.String());

	if (foldersHeight > 0) {
		_SetVisible(fFolders, fFoldersShown, true);
		fFolders->MoveTo(0, top);
		fFolders->ResizeTo(kWidth - 1, foldersHeight - 1);
		fFolders->Invalidate();
	} else
		_SetVisible(fFolders, fFoldersShown, false);

	// under the folders, the results show only once there is something to show
	float resultsHeight = fResults->PreferredHeight();
	bool showResults = true;
	if (fResults->IsEmpty()) {
		if (foldersHeight > 0 && !fResults->IsSearching())
			showResults = false;
		else
			resultsHeight = 60;
	}
	if (showResults) {
		_SetVisible(fResults, fResultsShown, true);
		fResults->MoveTo(0, top + foldersHeight);
		fResults->ResizeTo(kWidth - 1, resultsHeight);
	} else {
		resultsHeight = 0;
		_SetVisible(fResults, fResultsShown, false);
		fFolders->Invalidate();
	}
	ResizeTo(kWidth - 1, top + foldersHeight + resultsHeight + footerHeight);
}


void
LauncherWindow::FoldersChanged()
{
	_ShowResults();
}


status_t
LauncherWindow::RenameFolder(int32 group, const char* name)
{
	if (fCatalog == NULL)
		return B_ERROR;
	BString oldName(fCatalog->GroupName(group));
	status_t status = fCatalog->RenameGroup(group, name);
	if (status != B_OK)
		return status;
	// the folder of shortcuts on disk takes the new name too
	Nocturne::AppFolders::RenameFolder(oldName.String(), fCatalog->GroupName(group));
	fFolders->SetCatalog(fCatalog);
	return B_OK;
}


void
LauncherWindow::OpenFolder(int32 group)
{
	BString path;
	if (fCatalog == NULL || Nocturne::AppFolders::Prepare(*fCatalog, group, &path) != B_OK)
		return;
	entry_ref ref;
	if (get_ref_for_path(path.String(), &ref) != B_OK)
		return;
	Close();
	Nocturne::OpenRef(ref);
}


int32
LauncherWindow::CreateFolder()
{
	if (fCatalog == NULL)
		return -1;
	int32 group = fCatalog->AddGroup("New folder", "folder");
	fFolders->SetCatalog(fCatalog);
	return group;
}


void
LauncherWindow::SetFolderIcon(int32 group, const char* icon)
{
	if (fCatalog != NULL && fCatalog->SetGroupIcon(group, icon) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::MoveFolder(int32 group, int32 position)
{
	if (fCatalog != NULL && fCatalog->MoveGroup(group, position) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::DeleteFolder(int32 group)
{
	if (fCatalog != NULL && fCatalog->RemoveGroup(group) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


void
LauncherWindow::MoveApp(const Nocturne::AppEntry* app, int32 group)
{
	if (fCatalog != NULL && fCatalog->MoveApp(app, group) == B_OK)
		fFolders->SetCatalog(fCatalog);
}


// What was dragged in from Tracker goes to the folder it was dropped on.
void
LauncherWindow::AddItems(int32 group, BMessage* refs)
{
	if (fCatalog == NULL)
		return;
	bool added = false;
	entry_ref ref;
	for (int32 i = 0; refs->FindRef("refs", i, &ref) == B_OK; i++)
		added = fCatalog->AddItem(ref, group) == B_OK || added;
	if (added) {
		fFolders->SetCatalog(fCatalog);
		fFolders->Select(group);
	}
}


void
LauncherWindow::FocusInput()
{
	fInput->MakeFocus(true);
}


// Not BView::IsHidden(): that is also true while the window itself is hidden, which would
// make the counts of Show() and Hide() drift apart.
void
LauncherWindow::_SetVisible(BView* view, bool& shown, bool visible)
{
	if (shown == visible)
		return;
	if (visible)
		view->Show();
	else
		view->Hide();
	shown = visible;
}


bool
LauncherWindow::_FoldersWanted() const
{
	return fSettings.GetBool("folders", true) && fCatalog != NULL;
}


bool
LauncherWindow::_EmptyQuery() const
{
	return fInput->TextLength() == 0;
}


void
LauncherWindow::_StartCatalogScan()
{
	if (fScanning)
		return;
	fScanTime = system_time();
	ScanJob* job = new ScanJob;
	job->target = BMessenger(this);
	job->makeFolders = fSettings.GetBool("folders", true);
	thread_id thread = spawn_thread(ScanThread, "nocturne apps", B_LOW_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		return;
	}
	fScanning = true;
}


void
LauncherWindow::_StartSearch()
{
	delete fSearchTimer;
	fSearchTimer = NULL;
	BString text = fInput->Text();
	if (text.CountChars() < kMinQueryLength)
		return;

	// one search at a time: a newer one starts when the running one is done
	if (fSearching) {
		fSearchWanted = true;
		return;
	}

	SearchJob* job = new SearchJob();
	job->text = text;
	job->generation = atomic_get(&fLatestGeneration);
	job->latestGeneration = &fLatestGeneration;
	job->target = BMessenger(this);
	for (int32 i = 0; i < kGroupCount; i++)
		job->enabled[i] = fSettings.GetBool(kGroupKeys[i], true);
	job->actionsEnabled = fSettings.GetBool("actions", true);

	thread_id thread = spawn_thread(SearchThread, "nocturne search", B_NORMAL_PRIORITY, job);
	if (thread < 0 || resume_thread(thread) != B_OK) {
		delete job;
		return;
	}
	fSearching = true;
}


void
LauncherWindow::_SearchDone(BMessage* message)
{
	SearchJob* job = NULL;
	if (message->FindPointer("job", reinterpret_cast<void**>(&job)) != B_OK || job == NULL)
		return;
	fSearching = false;

	bool current = job->generation == atomic_get(&fLatestGeneration) && !fSearchWanted;
	if (current) {
		_ClearResults();
		for (int32 i = 0; i < job->results.CountItems(); i++)
			fResultList.AddItem(job->results.ItemAt(i));
		job->results.MakeEmpty();
		for (int32 i = 0; i < kGroupCount; i++) {
			fLiveQuery[i] = job->queries[i];
			job->queries[i] = NULL;
		}
		fResults->SetSearching(false);
		_ShowResults();
	}
	delete job;

	if (fSearchWanted || !current) {
		fSearchWanted = false;
		// the text changed while searching; search the latest text unless a timer is waiting
		if (fSearchTimer == NULL)
			_StartSearch();
	}
}
