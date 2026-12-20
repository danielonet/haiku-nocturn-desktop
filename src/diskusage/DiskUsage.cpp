/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Disk Usage: what takes up room on a disk, as a ring chart and a list of the largest
// folders.


#include <string.h>

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Node.h>
#include <Path.h>
#include <Roster.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "Scanner.h"
#include "Views.h"


static const char* const kSignature = "application/x-vnd.Nocturne-DiskUsage";
static const char* const kTrackerSignature = "application/x-vnd.Be-TRAK";

static const uint32 kMsgRescan = 'Resc';
static const uint32 kMsgStop = 'Stop';
static const uint32 kMsgOpen = 'Open';
static const uint32 kMsgGetInfo = 'Info';
static const uint32 kMsgTrash = 'Trsh';

// Tracker's own code for showing the info window of the refs
static const uint32 kTrackerGetInfo = 'Tinf';


// System folders and the folders Haiku itself needs are never moved to the Trash from here.
static bool
IsProtected(const BString& path)
{
	static const char* const kTrees[] = {"/boot/system", "/boot/home/config", "/boot/trash"};
	for (size_t i = 0; i < B_COUNT_OF(kTrees); i++) {
		if (path == kTrees[i] || path.StartsWith(BString(kTrees[i]) << "/"))
			return true;
	}
	return path == "/boot/home" || path == "/boot/home/Desktop";
}


class DiskUsageWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DiskUsageWindow")
								DiskUsageWindow();
	virtual						~DiskUsageWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			BMenuBar*			_BuildMenu();
			void				_ReadDisks();
			void				_Scan(dev_t device);
			void				_StopScan();
			void				_Show(Node* folder, int32 selected = 0);
			void				_Update();
			// the folder or file of the selected slice, or NULL
			Node*				_Selected() const;
			void				_Open();
			void				_GetInfo();
			void				_Trash();

			Nocturne::Settings	fSettings;
			std::vector<Disk>	fDisks;
			dev_t				fDevice;
			Scan*				fScan;
			Node*				fRoot;
			Node*				fFolder;
			std::vector<Slice>	fSlices;
			int32				fSelected;

			DisksView*			fDisksView;
			RingView*			fRings;
			LargestView*		fLargest;
			BStringView*		fCrumbs;
			BStringView*		fStatus;
			BButton*			fUpButton;
			BButton*			fInfoButton;
			BButton*			fTrashButton;
			BButton*			fOpenButton;
};


DiskUsageWindow::DiskUsageWindow()
	:
	BWindow(BRect(100, 80, 960, 660), "Disk Usage", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("diskusage"),
	fDevice(-1),
	fScan(NULL),
	fRoot(NULL),
	fFolder(NULL),
	fSelected(0)
{
	fSettings.Load();

	fDisksView = new DisksView();
	fRings = new RingView();
	fLargest = new LargestView();
	fCrumbs = new BStringView("crumbs", "");
	fCrumbs->SetTruncation(B_TRUNCATE_MIDDLE);
	fCrumbs->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fCrumbs->SetExplicitMinSize(BSize(50, B_SIZE_UNSET));
	fStatus = new BStringView("status", "");
	fStatus->SetTruncation(B_TRUNCATE_MIDDLE);
	fStatus->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fStatus->SetExplicitMinSize(BSize(50, B_SIZE_UNSET));
	BFont small(be_plain_font);
	small.SetSize(11);
	fStatus->SetFont(&small);

	fUpButton = new BButton("up", "\xe2\x80\xb9 Up", new BMessage(kMsgUp));
	fInfoButton = new BButton("info", "Get info", new BMessage(kMsgGetInfo));
	fTrashButton = new BButton("trash", "Trash", new BMessage(kMsgTrash));
	fOpenButton = new BButton("open", "Open in Tracker", new BMessage(kMsgOpen));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(_BuildMenu())
		.AddGroup(B_HORIZONTAL, 0)
			.Add(fDisksView)
			.Add(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER))
			.AddGroup(B_VERTICAL, 0)
				.AddGroup(B_HORIZONTAL, 10)
					.SetInsets(12, 10, 12, 4)
					.Add(fUpButton)
					.Add(fCrumbs)
				.End()
				.AddGroup(B_HORIZONTAL, 0)
					.SetInsets(0, 0, 8, 0)
					.Add(fRings, 3)
					.Add(fLargest, 1)
				.End()
				.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER))
				.AddGroup(B_HORIZONTAL, 8)
					.SetInsets(12, 8, 12, 8)
					.AddGlue()
					.Add(fInfoButton)
					.Add(fTrashButton)
					.Add(fOpenButton)
				.End()
			.End()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER))
		.AddGroup(B_HORIZONTAL)
			.SetInsets(10, 4, 10, 4)
			.Add(fStatus)
		.End();

	AddShortcut(B_UP_ARROW, B_COMMAND_KEY, new BMessage(kMsgUp));

	float left = fSettings.GetInt("left", -1);
	float top = fSettings.GetInt("top", -1);
	if (left >= 0 && top >= 0)
		MoveTo(left, top);
	else
		CenterOnScreen();

	_ReadDisks();
	_Scan(dev_for_path("/boot"));
}


DiskUsageWindow::~DiskUsageWindow()
{
	delete fScan;
	delete fRoot;
}


BMenuBar*
DiskUsageWindow::_BuildMenu()
{
	BMenuBar* bar = new BMenuBar("menu");

	BMenu* menu = new BMenu("File");
	menu->AddItem(new BMenuItem("Open in Tracker", new BMessage(kMsgOpen), 'O'));
	menu->AddItem(new BMenuItem("Get info", new BMessage(kMsgGetInfo), 'I'));
	menu->AddItem(new BMenuItem("Move to Trash", new BMessage(kMsgTrash), 'T'));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	bar->AddItem(menu);

	menu = new BMenu("Volume");
	menu->AddItem(new BMenuItem("Rescan", new BMessage(kMsgRescan), 'R'));
	menu->AddItem(new BMenuItem("Stop reading", new BMessage(kMsgStop), '.'));
	bar->AddItem(menu);

	menu = new BMenu("View");
	menu->AddItem(new BMenuItem("Up one folder", new BMessage(kMsgUp)));
	bar->AddItem(menu);
	return bar;
}


void
DiskUsageWindow::_ReadDisks()
{
	// the view owns the icons, so they are read again each time
	fDisks.clear();
	BVolumeRoster roster;
	BVolume volume;
	while (roster.GetNextVolume(&volume) == B_OK) {
		BDirectory root;
		char name[B_FILE_NAME_LENGTH];
		if (!volume.IsPersistent() || volume.Capacity() <= 0
			|| volume.GetRootDirectory(&root) != B_OK || volume.GetName(name) != B_OK)
			continue;
		BEntry entry;
		BPath path;
		if (root.GetEntry(&entry) != B_OK || entry.GetPath(&path) != B_OK)
			continue;
		Disk disk;
		disk.device = volume.Device();
		disk.name = name;
		disk.path = path.Path();
		disk.capacity = volume.Capacity();
		disk.used = volume.Capacity() - volume.FreeBytes();
		disk.icon = new BBitmap(BRect(0, 0, 31, 31), B_RGBA32);
		if (volume.GetIcon(disk.icon, B_LARGE_ICON) != B_OK) {
			delete disk.icon;
			disk.icon = NULL;
		}
		fDisks.push_back(disk);
	}
	fDisksView->SetDisks(fDisks, fDevice);
}


void
DiskUsageWindow::_Scan(dev_t device)
{
	_StopScan();
	delete fRoot;
	fRoot = NULL;
	fDevice = device;
	_ReadDisks();

	for (size_t i = 0; i < fDisks.size(); i++) {
		if (fDisks[i].device != device)
			continue;
		_Show(NULL);
		BString title("Reading ");
		title << fDisks[i].name << "\xe2\x80\xa6";
		fRings->SetScanning(title, "");
		fScan = new Scan(fDisks[i].path, BMessenger(this));
		if (fScan->Start() != B_OK) {
			Nocturne::Log::Error("cannot start reading %s", fDisks[i].path.String());
			_StopScan();
		}
		return;
	}
	_Show(NULL);
}


void
DiskUsageWindow::_StopScan()
{
	delete fScan;
	fScan = NULL;
}


void
DiskUsageWindow::_Show(Node* folder, int32 selected)
{
	fFolder = folder;
	fSelected = selected;
	MakeSlices(folder, fSlices);
	_Update();
}


Node*
DiskUsageWindow::_Selected() const
{
	if (fSelected < 0 || fSelected >= static_cast<int32>(fSlices.size()))
		return NULL;
	return fSlices[fSelected].node;
}


void
DiskUsageWindow::_Update()
{
	fRings->SetFolder(fFolder, fSelected);
	fLargest->SetFolder(fFolder, fSelected);

	// the path from the disk to the folder shown
	BString crumbs;
	for (Node* node = fFolder; node != NULL; node = node->parent) {
		BString name(node->name);
		if (node->parent == NULL) {
			for (size_t i = 0; i < fDisks.size(); i++) {
				if (fDisks[i].device == fDevice)
					name = fDisks[i].name;
			}
		}
		if (!crumbs.IsEmpty())
			name << " / ";
		crumbs.Prepend(name);
	}
	fCrumbs->SetText(crumbs);

	Node* node = _Selected();
	BString status;
	if (node != NULL) {
		status << node->Path() << " \xc2\xb7 " << SizeString(node->size);
		if (node->folder)
			status << " \xc2\xb7 " << node->files << (node->files == 1 ? " file" : " files");
		BString part;
		part.SetToFormat(" \xc2\xb7 %d%% of %s",
			static_cast<int>(node->size * 100 / std::max(fFolder->size, off_t(1))),
			fFolder->parent == NULL ? "all folders" : fFolder->name.String());
		status << part;
	}
	fStatus->SetText(status);

	fUpButton->SetEnabled(fFolder != NULL && fFolder->parent != NULL);
	fInfoButton->SetEnabled(node != NULL);
	fOpenButton->SetEnabled(fFolder != NULL);
	fTrashButton->SetEnabled(node != NULL && !IsProtected(node->Path()));
}


void
DiskUsageWindow::_Open()
{
	if (fFolder == NULL)
		return;
	// a file, and "Other", open the folder they are in
	Node* node = _Selected();
	if (node == NULL || !node->folder)
		node = fFolder;
	entry_ref ref;
	if (get_ref_for_path(node->Path(), &ref) != B_OK)
		return;
	BMessage message(B_REFS_RECEIVED);
	message.AddRef("refs", &ref);
	BMessenger(kTrackerSignature).SendMessage(&message);
}


void
DiskUsageWindow::_GetInfo()
{
	Node* node = _Selected();
	entry_ref ref;
	if (node == NULL || get_ref_for_path(node->Path(), &ref) != B_OK)
		return;
	BMessage message(kTrackerGetInfo);
	message.AddRef("refs", &ref);
	BMessenger(kTrackerSignature).SendMessage(&message);
}


void
DiskUsageWindow::_Trash()
{
	Node* node = _Selected();
	if (node == NULL || IsProtected(node->Path()))
		return;
	BString path(node->Path());

	BString text;
	text << "Move \"" << node->name << "\" (" << SizeString(node->size) << ") to the Trash?\n\n"
		<< "The space is free once the Trash is emptied.";
	BAlert* alert = new BAlert("Trash", text, "Cancel", "Move to Trash", NULL,
		B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	// Return must not remove anything
	alert->ButtonAt(0)->MakeDefault(true);
	if (alert->Go() != 1)
		return;

	BEntry entry(path);
	BVolume volume(fDevice);
	BPath trashPath;
	status_t status = entry.InitCheck();
	if (status == B_OK)
		status = find_directory(B_TRASH_DIRECTORY, &trashPath, true, &volume);
	if (status == B_OK) {
		BDirectory trash(trashPath.Path());
		BString name(node->name);
		for (int32 i = 2; trash.Contains(name); i++)
			name.SetToFormat("%s %" B_PRId32, node->name.String(), i);
		status = entry.MoveTo(&trash, name);
	}
	if (status != B_OK) {
		Nocturne::Log::Error("cannot move %s to the Trash: %s", path.String(), strerror(status));
		BString failed("Could not move it to the Trash: ");
		failed << strerror(status);
		(new BAlert("Trash", failed, "OK"))->Go();
		return;
	}
	// Tracker's Restore reads where it was from this
	BNode(&entry).WriteAttrString("_trk/original_path", &path);

	node->parent->Remove(node);
	_Show(fFolder);
}


bool
DiskUsageWindow::QuitRequested()
{
	fSettings.SetInt("left", static_cast<int32>(Frame().left));
	fSettings.SetInt("top", static_cast<int32>(Frame().top));
	fSettings.Save();
	return true;
}


void
DiskUsageWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgScanProgress:
		case kMsgScanDone:
		{
			void* scan = NULL;
			if (message->FindPointer("scan", &scan) != B_OK || scan != fScan || fScan == NULL)
				break;
			if (message->what == kMsgScanProgress) {
				BString title("Reading\xe2\x80\xa6 ");
				title << message->GetInt32("files", 0) << " files, "
					<< SizeString(message->GetInt64("bytes", 0));
				fRings->SetScanning(title, message->GetString("path", ""));
				break;
			}
			Node* result = fScan->TakeResult();
			if (result == NULL)
				break;
			_StopScan();
			fRoot = result;
			_Show(fRoot);
			break;
		}

		case kMsgDiskChosen:
		{
			int32 device;
			if (message->FindInt32("device", &device) == B_OK && device != fDevice)
				_Scan(device);
			break;
		}

		case kMsgSliceChosen:
			fSelected = message->GetInt32("index", 0);
			_Update();
			break;

		case kMsgSliceOpened:
		{
			Node* node = _Selected();
			if (node != NULL && node->folder && node->size > 0)
				_Show(node);
			break;
		}

		case kMsgUp:
		{
			if (fFolder == NULL || fFolder->parent == NULL)
				break;
			// the folder just left stays selected
			Node* left = fFolder;
			_Show(fFolder->parent);
			for (size_t i = 0; i < fSlices.size(); i++) {
				if (fSlices[i].node == left)
					fSelected = i;
			}
			_Update();
			break;
		}

		case kMsgRescan:
			_Scan(fDevice);
			break;

		case kMsgStop:
			if (fScan != NULL) {
				_StopScan();
				fRings->SetScanning("Reading stopped", "Volume \xe2\x80\xba Rescan reads it again");
			}
			break;

		case kMsgOpen:
			_Open();
			break;

		case kMsgGetInfo:
			_GetInfo();
			break;

		case kMsgTrash:
			_Trash();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


class DiskUsageApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "DiskUsageApp")

	DiskUsageApp()
		:
		BApplication(kSignature)
	{
	}

	virtual void
	ReadyToRun()
	{
		(new DiskUsageWindow())->Show();
	}
};


int
main()
{
	Nocturne::Log::Start("NocturneDiskUsage");
	try {
		DiskUsageApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
