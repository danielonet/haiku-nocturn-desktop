/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FilesWindow.h"

#include <string.h>

#include <Alert.h>
#include <Application.h>
#include <Directory.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <Node.h>
#include <NodeMonitor.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <Volume.h>

#include "FilesDefs.h"
#include "FilesLogic.h"
#include "FolderOperations.h"
#include "NameDialog.h"
#include "NocturneFormat.h"
#include "NocturneScreenFit.h"
#include "PreviewView.h"
#include "RecentList.h"


FilesWindow::FilesWindow(const char* path, const char* select)
	:
	BWindow(BRect(100, 80, 1060, 640), "Files", B_TITLED_WINDOW, B_AUTO_UPDATE_SIZE_LIMITS),
	fSettings("files"),
	fHistoryIndex(-1),
	fWatching(false),
	fReloadRunner(NULL),
	fPreviewGrewWindow(false)
{
	fSettings.Load();

	// each new window sits a little lower and further right than the last one
	static int32 sCount = 0;
	MoveBy((sCount % 8) * 28, (sCount % 8) * 28);
	sCount++;

	BMenuBar* menuBar = _BuildMenus();
	fToolbar = new PathBarView();
	fPlaces = new PlacesView();
	fFolderView = new FolderView();
	fScroll = new BScrollView("scroll", fFolderView, 0, false, true, B_NO_BORDER);
	fScroll->SetExplicitMinSize(BSize(320, 200));
	fPreview = new PreviewView();
	fPreview->Hide();
	fStatus = new StatusBarView();

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(menuBar)
		.Add(fToolbar)
		.AddGroup(B_HORIZONTAL, 0)
			.Add(fPlaces)
			.Add(fScroll)
			.Add(fPreview)
		.End()
		.Add(fStatus)
	.End();

	fFolderView->SetShowHidden(fSettings.GetBool("hidden", false));
	fHiddenItem->SetMarked(fFolderView->ShowHidden());
	_SetMode(fSettings.Get("mode", "icon") == "list" ? FolderView::kListMode
		: FolderView::kIconMode);

	watch_node(NULL, B_WATCH_MOUNT, this);

	if (_GoTo(path) != B_OK) {
		BPath home;
		find_directory(B_USER_DIRECTORY, &home);
		_GoTo(home.Path());
	}
	if (select != NULL)
		fFolderView->SelectName(select);

	Nocturne::FitWindowToScreen(this);
}


FilesWindow::~FilesWindow()
{
	delete fReloadRunner;
}


BMenuItem*
FilesWindow::_Item(const char* label, uint32 what, char shortcut, uint32 modifiers)
{
	BMenuItem* item = new BMenuItem(label, new BMessage(what), shortcut,
		modifiers == 0 ? B_COMMAND_KEY : modifiers);
	return item;
}


BMenuBar*
FilesWindow::_BuildMenus()
{
	BMenuBar* bar = new BMenuBar("menu");

	BMenu* file = new BMenu("File");
	file->AddItem(_Item("New Folder...", kMsgNewFolder, 'N'));
	file->AddItem(_Item("New Window", kMsgNewWindow, 'N', B_COMMAND_KEY | B_SHIFT_KEY));
	file->AddSeparatorItem();
	fOpenItem = _Item("Open", kMsgOpenSelection, 'O');
	file->AddItem(fOpenItem);
	fRenameItem = _Item("Rename...", kMsgRename, 'E');
	file->AddItem(fRenameItem);
	fTrashItem = _Item("Move to Trash", kMsgTrash, 'T');
	file->AddItem(fTrashItem);
	file->AddSeparatorItem();
	file->AddItem(_Item("Add to Bookmarks", kMsgAddBookmark, 'B'));
	file->AddSeparatorItem();
	file->AddItem(_Item("Close Window", B_QUIT_REQUESTED, 'W'));
	file->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	file->ItemAt(file->CountItems() - 1)->SetTarget(be_app);
	bar->AddItem(file);

	BMenu* edit = new BMenu("Edit");
	edit->AddItem(_Item("Select All", kMsgSelectAll, 'A'));
	bar->AddItem(edit);

	BMenu* view = new BMenu("View");
	fIconItem = _Item("As Icons", kMsgModeIcon, '1');
	view->AddItem(fIconItem);
	fListItem = _Item("As List", kMsgModeList, '2');
	view->AddItem(fListItem);
	view->AddSeparatorItem();
	BMenu* sort = new BMenu("Sort by");
	sort->AddItem(new BMenuItem("Name", new BMessage(kMsgSortName)));
	sort->AddItem(new BMenuItem("Size", new BMessage(kMsgSortSize)));
	sort->AddItem(new BMenuItem("Modified", new BMessage(kMsgSortModified)));
	sort->AddItem(new BMenuItem("Type", new BMessage(kMsgSortType)));
	view->AddItem(sort);
	fHiddenItem = _Item("Show Hidden Files", kMsgShowHidden, 'H', B_COMMAND_KEY | B_SHIFT_KEY);
	view->AddItem(fHiddenItem);
	view->AddItem(_Item("Refresh", kMsgRefresh, 'R'));
	bar->AddItem(view);

	BMenu* go = new BMenu("Go");
	fBackItem = _Item("Back", kMsgBack, B_LEFT_ARROW);
	go->AddItem(fBackItem);
	fForwardItem = _Item("Forward", kMsgForward, B_RIGHT_ARROW);
	go->AddItem(fForwardItem);
	fUpItem = _Item("Up", kMsgUp, B_UP_ARROW);
	go->AddItem(fUpItem);
	go->AddItem(_Item("Home", kMsgHome, 'H'));
	bar->AddItem(go);
	return bar;
}


status_t
FilesWindow::_GoTo(const char* path, bool record)
{
	BEntry entry(path, true);
	BPath real;
	entry_ref ref;
	node_ref node;
	if (entry.InitCheck() != B_OK || !entry.IsDirectory() || entry.GetRef(&ref) != B_OK
		|| entry.GetPath(&real) != B_OK || entry.GetNodeRef(&node) != B_OK) {
		Nocturne::Log::Error("cannot show %s", path);
		return B_ENTRY_NOT_FOUND;
	}

	if (fWatching)
		watch_node(&fWatched, B_STOP_WATCHING, this);
	fWatched = node;
	fWatching = watch_node(&fWatched, B_WATCH_DIRECTORY, this) == B_OK;

	fCurrent = real.Path();
	if (record) {
		fHistory.resize(fHistoryIndex + 1);
		fHistory.push_back(fCurrent);
		fHistoryIndex = static_cast<int32>(fHistory.size()) - 1;
	}

	fToolbar->ClearSearch();
	fFolderView->SetFilter("");
	fFolderView->SetFolder(ref);
	fPlaces->SetCurrent(fCurrent.String());
	fToolbar->SetPath(fCurrent.String());

	BString title(fCurrent == "/" ? "/" : real.Leaf());
	title << " - " << fCurrent;
	SetTitle(title.String());
	_UpdateState();
	fFolderView->MakeFocus(true);
	return B_OK;
}


void
FilesWindow::_Step(int32 direction)
{
	int32 target = fHistoryIndex + direction;
	if (target < 0 || target >= static_cast<int32>(fHistory.size()))
		return;
	BString path(fHistory[target]);
	if (_GoTo(path.String(), false) == B_OK)
		fHistoryIndex = target;
}


// A picture or a sound that is the only thing selected shows in the panel on the right.
void
FilesWindow::_UpdatePreview()
{
	FileItem item;
	if (fFolderView->CountSelected() == 1 && fFolderView->FirstSelected(item)
		&& PreviewView::Wants(item)) {
		fPreview->SetItem(item);
		if (fPreview->IsHidden()) {
			fPreview->Show();
			// the files keep their room: the window grows by the width of the panel, when the
			// screen has it
			if (Frame().right + kPreviewWidth < BScreen(this).Frame().right) {
				ResizeBy(kPreviewWidth, 0);
				fPreviewGrewWindow = true;
			}
		}
		return;
	}
	fPreview->Clear();
	if (!fPreview->IsHidden()) {
		fPreview->Hide();
		if (fPreviewGrewWindow) {
			ResizeBy(-kPreviewWidth, 0);
			fPreviewGrewWindow = false;
		}
	}
}


void
FilesWindow::_UpdateState()
{
	bool canBack = fHistoryIndex > 0;
	bool canForward = fHistoryIndex + 1 < static_cast<int32>(fHistory.size());
	bool list = fFolderView->Mode() == FolderView::kListMode;
	fToolbar->SetState(canBack, canForward, list);
	fBackItem->SetEnabled(canBack);
	fForwardItem->SetEnabled(canForward);
	fUpItem->SetEnabled(fCurrent != "/");
	fIconItem->SetMarked(!list);
	fListItem->SetMarked(list);

	int32 selected = fFolderView->CountSelected();
	fOpenItem->SetEnabled(selected > 0);
	fRenameItem->SetEnabled(selected == 1);
	fTrashItem->SetEnabled(selected > 0);

	BString right;
	BVolume volume(fFolderView->Folder().device);
	char name[B_FILE_NAME_LENGTH];
	if (volume.InitCheck() == B_OK && volume.GetName(name) == B_OK) {
		right << Nocturne::FormatBytes(static_cast<double>(volume.FreeBytes())) << " free on "
			<< name;
	}
	fStatus->SetTexts(SummaryText(fFolderView->CountItems(), selected,
		fFolderView->SelectedBytes()).String(), right.String());
}


void
FilesWindow::_SetMode(FolderView::ViewMode mode)
{
	fFolderView->SetMode(mode);
	fSettings.Set("mode", mode == FolderView::kListMode ? "list" : "icon");
	fSettings.Save();
	_UpdateState();
}


void
FilesWindow::_Alert(const char* text)
{
	(new BAlert("Files", text, "OK", NULL, NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT))->Go(NULL);
}


void
FilesWindow::_ScheduleReload()
{
	if (fReloadRunner != NULL)
		return;
	// one reading for a burst of changes, such as a copy of many files
	BMessage reload(kMsgReload);
	fReloadRunner = new BMessageRunner(this, &reload, 250000, 1);
}


void
FilesWindow::_Open(BMessage* message)
{
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
		BEntry entry(&ref, true);
		BPath path;
		if (entry.GetPath(&path) == B_OK)
			RecentList::Add(path.Path());
		if (entry.IsDirectory() && path.InitCheck() == B_OK) {
			if (i == 0)
				_GoTo(path.Path());
			else
				(new FilesWindow(path.Path()))->Show();
			continue;
		}
		status_t status = be_roster->Launch(&ref);
		if (status != B_OK && status != B_ALREADY_RUNNING) {
			Nocturne::Log::Error("cannot open %s: %s", ref.name, strerror(status));
			BString text("Could not open \"");
			text << ref.name << "\": " << strerror(status);
			_Alert(text.String());
		}
	}
}


void
FilesWindow::_Trash()
{
	BMessage selected;
	if (!fFolderView->SelectedRefs(&selected))
		return;
	BString failed;
	entry_ref ref;
	for (int32 i = 0; selected.FindRef("refs", i, &ref) == B_OK; i++) {
		status_t status = MoveToTrash(ref);
		if (status != B_OK) {
			Nocturne::Log::Error("cannot move %s to the Trash: %s", ref.name, strerror(status));
			failed << "\"" << ref.name << "\": " << strerror(status) << "\n";
		}
	}
	fFolderView->Reload();
	if (failed.Length() > 0) {
		BString text("Could not move to the Trash:\n");
		text << failed;
		_Alert(text.String());
	}
}


void
FilesWindow::_Drop(BMessage* message)
{
	entry_ref target;
	if (message->FindRef("target", &target) != B_OK)
		return;
	BString failed;
	entry_ref ref;
	for (int32 i = 0; message->FindRef("refs", i, &ref) == B_OK; i++) {
		BEntry entry(&ref);
		BEntry parent;
		entry_ref parentRef;
		if (entry.GetParent(&parent) == B_OK && parent.GetRef(&parentRef) == B_OK
			&& parentRef == target)
			continue;
		status_t status = MoveIntoFolder(ref, target);
		if (status == B_CROSS_DEVICE_LINK) {
			failed << "\"" << ref.name << "\": it is on another disk. Copying between disks is "
				"not done here yet; use Tracker.\n";
		} else if (status == B_FILE_EXISTS)
			failed << "\"" << ref.name << "\": a file with this name is already there.\n";
		else if (status == B_BAD_VALUE)
			failed << "\"" << ref.name << "\": a folder cannot go into itself.\n";
		else if (status != B_OK) {
			Nocturne::Log::Error("cannot move %s: %s", ref.name, strerror(status));
			failed << "\"" << ref.name << "\": " << strerror(status) << "\n";
		}
	}
	fFolderView->Reload();
	if (failed.Length() > 0) {
		BString text("Could not move:\n");
		text << failed;
		_Alert(text.String());
	}
}


void
FilesWindow::_AskName(const char* title, const char* initial, uint32 what)
{
	(new NameDialog(this, title, initial, new BMessage(what)))->Show();
}


void
FilesWindow::_Rename(BMessage* message)
{
	BString name;
	if (message->FindString("name", &name) != B_OK)
		return;
	status_t status = RenameItem(fRenaming, name.String());
	if (status == B_FILE_EXISTS) {
		_Alert("A file with this name is already there.");
		return;
	}
	if (status != B_OK) {
		Nocturne::Log::Error("cannot rename %s: %s", fRenaming.name, strerror(status));
		_Alert(strerror(status));
		return;
	}
	fFolderView->Reload();
	fFolderView->SelectName(name.String());
}


void
FilesWindow::_NewFolder(BMessage* message)
{
	BString name;
	if (message->FindString("name", &name) != B_OK)
		return;
	status_t status = CreateFolder(fFolderView->Folder(), name.String());
	if (status == B_FILE_EXISTS) {
		_Alert("A file with this name is already there.");
		return;
	}
	if (status != B_OK) {
		Nocturne::Log::Error("cannot create %s: %s", name.String(), strerror(status));
		_Alert(strerror(status));
		return;
	}
	fFolderView->Reload();
	fFolderView->SelectName(name.String());
}


// Another window may have opened something since: the recent list is read again.
void
FilesWindow::WindowActivated(bool active)
{
	BWindow::WindowActivated(active);
	if (active)
		fPlaces->Rebuild();
}


bool
FilesWindow::QuitRequested()
{
	watch_node(&fWatched, B_STOP_WATCHING, this);
	watch_node(NULL, B_STOP_WATCHING, this);
	// the last window closes the program
	if (be_app->CountWindows() <= 1)
		be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
FilesWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgGoTo:
		{
			BString path;
			if (message->FindString("path", &path) == B_OK && _GoTo(path.String()) != B_OK)
				_Alert("This folder cannot be opened.");
			break;
		}
		case kMsgBack:
			_Step(-1);
			break;
		case kMsgForward:
			_Step(1);
			break;
		case kMsgUp:
			if (fCurrent != "/")
				_GoTo(ParentPath(fCurrent.String()).String());
			break;
		case kMsgHome:
		{
			BPath home;
			if (find_directory(B_USER_DIRECTORY, &home) == B_OK)
				_GoTo(home.Path());
			break;
		}
		case kMsgRefresh:
			fPlaces->Rebuild();
			fFolderView->Reload();
			break;
		case kMsgReload:
			delete fReloadRunner;
			fReloadRunner = NULL;
			if (fFolderView->Reload() != B_OK) {
				// the folder is gone: show the one above it
				_GoTo(ParentPath(fCurrent.String()).String());
			}
			break;
		case kMsgModeIcon:
			_SetMode(FolderView::kIconMode);
			break;
		case kMsgModeList:
			_SetMode(FolderView::kListMode);
			break;
		case kMsgSortName:
			fFolderView->SetSort(kSortByName);
			break;
		case kMsgSortSize:
			fFolderView->SetSort(kSortBySize);
			break;
		case kMsgSortModified:
			fFolderView->SetSort(kSortByModified);
			break;
		case kMsgSortType:
			fFolderView->SetSort(kSortByType);
			break;
		case kMsgShowHidden:
			fFolderView->SetShowHidden(!fFolderView->ShowHidden());
			fHiddenItem->SetMarked(fFolderView->ShowHidden());
			fSettings.SetBool("hidden", fFolderView->ShowHidden());
			fSettings.Save();
			break;
		case kMsgFilter:
			fFolderView->SetFilter(fToolbar->SearchText());
			break;
		case kMsgSelectionChanged:
			_UpdateState();
			_UpdatePreview();
			break;
		case kMsgSelectAll:
			fFolderView->SelectAll();
			break;
		case kMsgOpenSelection:
		{
			BMessage open(kMsgOpenItem);
			if (fFolderView->SelectedRefs(&open))
				_Open(&open);
			break;
		}
		case kMsgOpenItem:
			_Open(message);
			break;
		case kMsgTrash:
			_Trash();
			break;
		case kMsgDropped:
			_Drop(message);
			break;
		case kMsgRename:
		{
			FileItem item;
			if (fFolderView->CountSelected() == 1 && fFolderView->FirstSelected(item)) {
				fRenaming = item.ref;
				_AskName("Rename", item.name.String(), kMsgRenameTo);
			}
			break;
		}
		case kMsgRenameTo:
			_Rename(message);
			break;
		case kMsgNewFolder:
		{
			BString name = FreeName("New folder",
				[](const char* candidate, void* context) {
					return NameTaken(*static_cast<entry_ref*>(context), candidate);
				}, const_cast<entry_ref*>(&fFolderView->Folder()));
			_AskName("New Folder", name.String(), kMsgNewFolderNamed);
			break;
		}
		case kMsgNewFolderNamed:
			_NewFolder(message);
			break;
		case kMsgNewWindow:
			(new FilesWindow(fCurrent.String()))->Show();
			break;
		case kMsgAddBookmark:
			PlacesView::AddBookmark(fCurrent.String());
			fPlaces->Rebuild();
			break;
		case kMsgClearRecent:
			RecentList::Clear();
			fPlaces->Rebuild();
			break;
		case kMsgRemoveBookmark:
		{
			BString path;
			if (message->FindString("path", &path) == B_OK) {
				PlacesView::RemoveBookmark(path.String());
				fPlaces->Rebuild();
			}
			break;
		}
		case B_NODE_MONITOR:
		{
			int32 opcode = 0;
			message->FindInt32("opcode", &opcode);
			if (opcode == B_DEVICE_MOUNTED || opcode == B_DEVICE_UNMOUNTED)
				fPlaces->Rebuild();
			else
				_ScheduleReload();
			break;
		}
		default:
			if (fPreview->HandleMessage(message))
				break;
			BWindow::MessageReceived(message);
			break;
	}
}
