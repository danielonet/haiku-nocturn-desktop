/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Disk Usage: what takes up room on a disk, as a ring chart and a list of the largest
// folders, with a panel about the folder or file that was clicked.


#include <string.h>

#include <Alert.h>
#include <Application.h>
#include <Bitmap.h>
#include <Button.h>
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <GroupView.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <MenuBar.h>
#include <MenuItem.h>
#include <Node.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <SeparatorView.h>
#include <StringView.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "InfoView.h"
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
static const uint32 kMsgCollapseInfo = 'Clps';
static const uint32 kMsgCloseInfo = 'Clos';

static const float kRightWidth = 315;
static const float kRightMinWidth = 260;
// the size of the window on a screen that has room for it
static const float kWindowWidth = 1040;
static const float kWindowHeight = 680;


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


// the icon beside the title of the info panel
class IconView : public BView {
public:
	IconView()
		:
		BView("icon", B_WILL_DRAW),
		fIcon(NULL)
	{
		SetExplicitMinSize(BSize(B_MINI_ICON - 1, B_MINI_ICON - 1));
		SetExplicitMaxSize(BSize(B_MINI_ICON - 1, B_MINI_ICON - 1));
		SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	}

	virtual ~IconView()
	{
		delete fIcon;
	}

	void SetNode(const Node* node)
	{
		delete fIcon;
		fIcon = NodeIcon(node, B_MINI_ICON);
		Invalidate();
	}

	virtual void Draw(BRect update)
	{
		if (fIcon == NULL)
			return;
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmap(fIcon, B_ORIGIN);
	}

private:
	BBitmap*	fIcon;
};


class DiskUsageWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DiskUsageWindow")
								DiskUsageWindow();
	virtual						~DiskUsageWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			BMenuBar*			_BuildMenu();
			BView*				_BuildInfoPanel();
			void				_ReadDisks();
			void				_Scan(dev_t device);
			void				_StopScan();
			void				_Show(Node* folder, Node* selected = NULL);
			void				_Update();
			void				_UpdateInfo();
			// the used space of the disk shown
			off_t				_Used() const;
			bool				_CanTrash(const Node* node) const;
			void				_ShowInfo(bool show);
			void				_CollapseInfo(bool collapse);
			void				_Open();
			void				_Trash();

			Nocturne::Settings	fSettings;
			std::vector<Disk>	fDisks;
			dev_t				fDevice;
			Scan*				fScan;
			Node*				fRoot;
			Node*				fFolder;
			// what was clicked, in fFolder or deeper; NULL for none
			Node*				fSelected;
			bool				fInfoShown;
			bool				fInfoCollapsed;

			DisksView*			fDisksView;
			RingView*			fRings;
			LargestView*		fLargest;
			BView*				fInfoPanel;
			IconView*			fInfoIcon;
			BStringView*		fInfoTitle;
			InfoView*			fInfo;
			BStringView*		fStatus;
			BButton*			fCollapseButton;
			BButton*			fTrashButton;
			BButton*			fOpenButton;
};


DiskUsageWindow::DiskUsageWindow()
	:
	BWindow(BRect(0, 0, kWindowWidth - 1, kWindowHeight - 1), "Disk Usage", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("diskusage"),
	fDevice(-1),
	fScan(NULL),
	fRoot(NULL),
	fFolder(NULL),
	fSelected(NULL),
	fInfoShown(true),
	fInfoCollapsed(false)
{
	fSettings.Load();

	fDisksView = new DisksView();
	fRings = new RingView();
	fLargest = new LargestView();
	fStatus = new BStringView("status", "");
	fStatus->SetTruncation(B_TRUNCATE_MIDDLE);
	fStatus->SetAlignment(B_ALIGN_CENTER);
	fStatus->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fStatus->SetExplicitMinSize(BSize(50, B_SIZE_UNSET));
	BFont small(be_plain_font);
	small.SetSize(11);
	fStatus->SetFont(&small);

	BButton* rescanButton = new BButton("rescan", "Rescan", new BMessage(kMsgRescan));
	fOpenButton = new BButton("open", "Open in Tracker", new BMessage(kMsgOpen));
	fTrashButton = new BButton("trash", "Move to Trash", new BMessage(kMsgTrash));
	BButton* buttons[] = {rescanButton, fOpenButton, fTrashButton};
	for (size_t i = 0; i < B_COUNT_OF(buttons); i++)
		buttons[i]->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));

	BGroupView* sidebar = new BGroupView(B_VERTICAL, 0);
	sidebar->SetViewUIColor(B_PANEL_BACKGROUND_COLOR, B_DARKEN_1_TINT);
	sidebar->SetExplicitMaxSize(BSize(fDisksView->ExplicitMaxSize().width, B_SIZE_UNLIMITED));
	BLayoutBuilder::Group<>(sidebar)
		.Add(fDisksView)
		.AddGroup(B_VERTICAL, 6)
			.SetInsets(10, 8, 10, 10)
			.Add(rescanButton)
			.Add(fOpenButton)
			.Add(fTrashButton)
		.End();

	BGroupView* right = new BGroupView(B_VERTICAL, 0);
	right->SetExplicitMinSize(BSize(kRightMinWidth, B_SIZE_UNSET));
	right->SetExplicitMaxSize(BSize(kRightWidth, B_SIZE_UNLIMITED));
	BLayoutBuilder::Group<>(right)
		.Add(fLargest)
		.Add(_BuildInfoPanel())
		// takes room only when the panel is closed or folded away
		.AddGlue(0.0f);

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(_BuildMenu())
		.AddGroup(B_HORIZONTAL, 0)
			.Add(sidebar)
			.Add(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER))
			.AddGroup(B_VERTICAL, 0)
				.Add(fRings)
				.AddGroup(B_HORIZONTAL)
					.SetInsets(10, 4, 10, 10)
					.Add(fStatus)
				.End()
			.End()
			.Add(new BSeparatorView(B_VERTICAL, B_PLAIN_BORDER))
			.Add(right);

	AddShortcut(B_UP_ARROW, B_COMMAND_KEY, new BMessage(kMsgUp));
	_ShowInfo(false);

	// the size it had, but never more than the screen holds with the tab and the top bar
	BRect screen = BScreen(this).Frame();
	ResizeTo(std::min<float>(fSettings.GetInt("width", kWindowWidth), screen.Width() - 20),
		std::min<float>(fSettings.GetInt("height", kWindowHeight), screen.Height() - 80));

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

	menu = new BMenu("Help");
	menu->AddItem(new BMenuItem("About Disk Usage", new BMessage(B_ABOUT_REQUESTED)));
	bar->AddItem(menu);
	return bar;
}


BView*
DiskUsageWindow::_BuildInfoPanel()
{
	fInfoIcon = new IconView();
	fInfoTitle = new BStringView("title", "");
	fInfoTitle->SetFont(be_bold_font);
	fInfoTitle->SetTruncation(B_TRUNCATE_END);
	fInfoTitle->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNSET));
	fInfoTitle->SetExplicitMinSize(BSize(40, B_SIZE_UNSET));
	fCollapseButton = new BButton("collapse", "Collapse Info \xe2\x86\x92",
		new BMessage(kMsgCollapseInfo));
	BButton* close = new BButton("close", "\xc3\x97", new BMessage(kMsgCloseInfo));
	close->SetExplicitMinSize(BSize(24, B_SIZE_UNSET));
	close->SetExplicitMaxSize(BSize(24, B_SIZE_UNSET));
	fInfo = new InfoView();

	BGroupView* panel = new BGroupView(B_VERTICAL, 0);
	BLayoutBuilder::Group<>(panel)
		.Add(new BSeparatorView(B_HORIZONTAL, B_PLAIN_BORDER))
		.AddGroup(B_HORIZONTAL, 6)
			.SetInsets(10, 8, 8, 4)
			.Add(fInfoTitle)
			.Add(fInfoIcon)
			.Add(fCollapseButton)
			.Add(close)
		.End()
		.Add(fInfo);
	fInfoPanel = panel;
	return panel;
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
	// the views still point into the old tree
	_Show(NULL);
	delete fRoot;
	fRoot = NULL;
	fDevice = device;
	_ReadDisks();

	for (size_t i = 0; i < fDisks.size(); i++) {
		if (fDisks[i].device != device)
			continue;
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
}


void
DiskUsageWindow::_StopScan()
{
	delete fScan;
	fScan = NULL;
}


void
DiskUsageWindow::_Show(Node* folder, Node* selected)
{
	fFolder = folder;
	fSelected = selected;
	if (selected == NULL)
		_ShowInfo(false);
	_Update();
}


void
DiskUsageWindow::_Update()
{
	fRings->SetFolder(fFolder, fSelected);
	fLargest->SetFolder(fFolder, fSelected);
	fDisksView->SetInspected(fSelected);
	_UpdateInfo();

	BString status;
	Node* node = fSelected != NULL ? fSelected : fFolder;
	if (node != NULL) {
		status << node->Path() << " \xc2\xb7 " << SizeString(node->size);
		if (node->folder) {
			status << " \xc2\xb7 " << Grouped(node->files)
				<< (node->files == 1 ? " file" : " files");
		}
		if (node->parent != NULL) {
			BString part;
			part.SetToFormat(" \xc2\xb7 %d%% of %s",
				static_cast<int>(node->size * 100 / std::max(node->parent->size, off_t(1))),
				node->parent->parent == NULL ? "all folders" : node->parent->name.String());
			status << part;
		}
	}
	fStatus->SetText(status);

	fOpenButton->SetEnabled(fFolder != NULL);
	fTrashButton->SetEnabled(_CanTrash(fSelected));
}


void
DiskUsageWindow::_UpdateInfo()
{
	Node* node = fInfoShown ? fSelected : NULL;
	fInfo->SetNode(node, _Used());
	fInfoIcon->SetNode(node);
	BString title;
	if (node != NULL)
		title << "Info: " << node->name;
	fInfoTitle->SetText(title);
}


off_t
DiskUsageWindow::_Used() const
{
	for (size_t i = 0; i < fDisks.size(); i++) {
		if (fDisks[i].device == fDevice)
			return fDisks[i].used;
	}
	return 0;
}


bool
DiskUsageWindow::_CanTrash(const Node* node) const
{
	// the node without a parent is the disk itself
	return node != NULL && node->parent != NULL && !IsProtected(node->Path());
}


void
DiskUsageWindow::_ShowInfo(bool show)
{
	// Hide() and Show() count, so they are called only on a change
	if (show == fInfoShown)
		return;
	fInfoShown = show;
	if (show)
		fInfoPanel->Show();
	else
		fInfoPanel->Hide();
}


void
DiskUsageWindow::_CollapseInfo(bool collapse)
{
	if (collapse == fInfoCollapsed)
		return;
	fInfoCollapsed = collapse;
	if (collapse)
		fInfo->Hide();
	else
		fInfo->Show();
	fCollapseButton->SetLabel(collapse ? "Expand Info" : "Collapse Info \xe2\x86\x92");
}


void
DiskUsageWindow::_Open()
{
	if (fFolder == NULL)
		return;
	// a file opens the folder it is in
	Node* node = fSelected != NULL ? fSelected : fFolder;
	if (!node->folder)
		node = node->parent;
	entry_ref ref;
	if (get_ref_for_path(node->Path(), &ref) != B_OK)
		return;
	BMessage message(B_REFS_RECEIVED);
	message.AddRef("refs", &ref);
	BMessenger(kTrackerSignature).SendMessage(&message);
}


void
DiskUsageWindow::_Trash()
{
	Node* node = fSelected;
	if (!_CanTrash(node))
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

	// let go of it before it is deleted; it can be the folder shown, after "Get info"
	_Show(node == fFolder ? node->parent : fFolder);
	node->parent->Remove(node);
	_ReadDisks();
	_Update();
}


bool
DiskUsageWindow::QuitRequested()
{
	fSettings.SetInt("left", static_cast<int32>(Frame().left));
	fSettings.SetInt("top", static_cast<int32>(Frame().top));
	fSettings.SetInt("width", static_cast<int32>(Frame().Width()) + 1);
	fSettings.SetInt("height", static_cast<int32>(Frame().Height()) + 1);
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

		case kMsgNodeChosen:
		case kMsgNodeOpened:
		{
			void* source = NULL;
			int32 index;
			if (message->FindPointer("source", &source) != B_OK
				|| message->FindInt32("index", &index) != B_OK)
				break;
			Node* node = source == fRings ? fRings->NodeAt(index) : fLargest->NodeAt(index);
			if (node == NULL)
				break;
			if (message->what == kMsgNodeOpened && node->folder && node->size > 0) {
				_Show(node);
				break;
			}
			fSelected = node;
			_ShowInfo(true);
			_Update();
			break;
		}

		case kMsgUp:
			// the folder just left stays selected
			if (fFolder != NULL && fFolder->parent != NULL)
				_Show(fFolder->parent, fFolder);
			break;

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
			if (fSelected == NULL)
				fSelected = fFolder;
			if (fSelected == NULL)
				break;
			_ShowInfo(true);
			_CollapseInfo(false);
			_Update();
			break;

		case kMsgCollapseInfo:
			_CollapseInfo(!fInfoCollapsed);
			break;

		case kMsgCloseInfo:
			_ShowInfo(false);
			break;

		case B_ABOUT_REQUESTED:
			be_app->PostMessage(B_ABOUT_REQUESTED);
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

	virtual void
	AboutRequested()
	{
		BAlert* alert = new BAlert("About", "Disk Usage\n\nWhat takes up room on a disk.\n"
			"Part of Nocturne.", "OK");
		alert->Go(NULL);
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
