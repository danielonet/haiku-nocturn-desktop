/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "KeymapWindow.h"

#include <string.h>

#include <Alert.h>
#include <Application.h>
#include <Directory.h>
#include <Entry.h>
#include <LayoutBuilder.h>
#include <Menu.h>
#include <ScrollView.h>
#include <StringItem.h>
#include <StringView.h>

#include "KeymapBytes.h"
#include "KeymapFiles.h"
#include "Keymaps.h"
#include "NocturneScreenFit.h"


static const uint32 kMsgSystem = 'kmsy';
static const uint32 kMsgUser = 'kmus';
static const uint32 kMsgDeadKey = 'kmdk';
static const uint32 kMsgSwap = 'kmsw';
static const uint32 kMsgDefaults = 'kmdf';
static const uint32 kMsgRevert = 'kmrv';
static const uint32 kMsgAnsi = 'kmla';
static const uint32 kMsgIso = 'kmli';
static const uint32 kMsgOpen = 'kmop';
static const uint32 kMsgSave = 'kmsv';
static const uint32 kMsgPoll = 'kmpl';

static const bigtime_t kPollInterval = 50000;
static const char* const kDefaultKeymap = "US-International";


static void
ShowError(const char* text)
{
	(new BAlert("Keymap", text, "OK", NULL, NULL, B_WIDTH_AS_USUAL, B_STOP_ALERT))->Go(NULL);
}


KeymapWindow::KeymapWindow()
	:
	BWindow(BRect(120, 90, 1020, 560), "Keymap", B_TITLED_WINDOW,
		B_ASYNCHRONOUS_CONTROLS | B_AUTO_UPDATE_SIZE_LIMITS),
	fOpenPanel(NULL),
	fSavePanel(NULL),
	fPoller(NULL),
	fSettings("keymap")
{
	fSettings.Load();
	ListSystemKeymaps(fSystemKeymaps);
	ListUserKeymaps(fUserKeymaps);

	// what Revert goes back to
	BPath current;
	if (CurrentKeymapPath(current) == B_OK)
		ReadFileBytes(current.Path(), fOriginal);
	_Reload();

	fMenuBar = new BMenuBar("menu");
	BMenu* fileMenu = new BMenu("File");
	fileMenu->AddItem(new BMenuItem("Open" B_UTF8_ELLIPSIS, new BMessage(kMsgOpen), 'O'));
	fileMenu->AddItem(new BMenuItem("Save As" B_UTF8_ELLIPSIS, new BMessage(kMsgSave), 'S'));
	fileMenu->AddSeparatorItem();
	fileMenu->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	fMenuBar->AddItem(fileMenu);
	BMenu* layoutMenu = new BMenu("Layout");
	layoutMenu->SetRadioMode(true);
	fAnsiItem = new BMenuItem("ANSI keyboard", new BMessage(kMsgAnsi));
	fIsoItem = new BMenuItem("ISO keyboard", new BMessage(kMsgIso));
	layoutMenu->AddItem(fAnsiItem);
	layoutMenu->AddItem(fIsoItem);
	fMenuBar->AddItem(layoutMenu);

	fSystemList = new BListView("system");
	fSystemList->SetSelectionMessage(new BMessage(kMsgSystem));
	for (size_t i = 0; i < fSystemKeymaps.size(); i++)
		fSystemList->AddItem(new BStringItem(fSystemKeymaps[i].Leaf()));
	fUserList = new BListView("user");
	fUserList->SetSelectionMessage(new BMessage(kMsgUser));
	for (size_t i = 0; i < fUserKeymaps.size(); i++)
		fUserList->AddItem(new BStringItem(fUserKeymaps[i].Leaf()));
	BScrollView* systemScroll = new BScrollView("systemScroll", fSystemList, 0, false, true);
	BScrollView* userScroll = new BScrollView("userScroll", fUserList, 0, false, true);
	systemScroll->SetExplicitMinSize(BSize(190, 120));
	userScroll->SetExplicitMinSize(BSize(190, 80));
	userScroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 140));

	fKeyboard = new KeyboardView();
	fKeyboard->SetKeymap(&fKeymap);

	fDeadMenu = new BMenu("Select dead keys");
	static const char* const kDeadKeys[] = {"None", "Acute", "Grave", "Circumflex", "Diaeresis",
		"Tilde"};
	for (int32 i = 0; i < 6; i++) {
		BMessage* message = new BMessage(kMsgDeadKey);
		message->AddInt32("dead", i);
		fDeadMenu->AddItem(new BMenuItem(kDeadKeys[i], message));
	}
	BMenuField* deadField = new BMenuField("deadKeys", NULL, fDeadMenu);

	fSwapButton = new BButton("swap", "", new BMessage(kMsgSwap));
	fSample = new BTextControl("sample", "Sample and clipboard:", "", NULL);

	BButton* defaults = new BButton("defaults", "Defaults", new BMessage(kMsgDefaults));
	BButton* revert = new BButton("revert", "Revert", new BMessage(kMsgRevert));

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_INSETS)
			.AddGroup(B_VERTICAL, B_USE_SMALL_SPACING, 0.0f)
				.Add(new BStringView("systemLabel", "System:"))
				.Add(systemScroll)
				.Add(new BStringView("userLabel", "User:"))
				.Add(userScroll)
			.End()
			.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING, 1.0f)
				.Add(fKeyboard)
				.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
					.Add(deadField)
					.AddGlue()
					.Add(fSwapButton)
				.End()
				.Add(fSample)
				.AddGroup(B_HORIZONTAL, B_USE_DEFAULT_SPACING)
					.AddGlue()
					.Add(defaults)
					.Add(revert)
				.End()
			.End()
		.End();

	// the layout of the picture the person chose last time
	bool iso = fSettings.GetInt("iso", 0) != 0;
	fKeyboard->SetIso(iso);
	(iso ? fIsoItem : fAnsiItem)->SetMarked(true);
	fDeadMenu->ItemAt(0)->SetMarked(true);
	fSystemList->SetTarget(this);
	fUserList->SetTarget(this);
	fMenuBar->SetTargetForItems(this);
	fDeadMenu->SetTargetForItems(this);

	_UpdateSwapButton();
	_SelectCurrent();
	fSystemList->MakeFocus(false);
	fSample->MakeFocus(true);

	BMessage poll(kMsgPoll);
	fPoller = new BMessageRunner(BMessenger(this), &poll, kPollInterval);

	Nocturne::FitWindowToScreen(this);
}


KeymapWindow::~KeymapWindow()
{
	delete fPoller;
	delete fOpenPanel;
	delete fSavePanel;
}


bool
KeymapWindow::QuitRequested()
{
	Nocturne::Log::Info("closed");
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
KeymapWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPoll:
			fKeyboard->Poll();
			break;
		case kMsgSystem:
		case kMsgUser: {
			int32 index = -1;
			if (message->FindInt32("index", &index) != B_OK || index < 0)
				break;
			bool system = message->what == kMsgSystem;
			const std::vector<BPath>& keymaps = system ? fSystemKeymaps : fUserKeymaps;
			if (index >= static_cast<int32>(keymaps.size()))
				break;
			(system ? fUserList : fSystemList)->DeselectAll();
			_Use(keymaps[index]);
			break;
		}
		case kMsgDeadKey: {
			int32 dead = 0;
			if (message->FindInt32("dead", &dead) != B_OK)
				break;
			for (int32 i = 0; i < fDeadMenu->CountItems(); i++)
				fDeadMenu->ItemAt(i)->SetMarked(i == dead);
			fKeyboard->SetDeadKey(static_cast<uint8>(dead));
			break;
		}
		case kMsgSwap: {
			BPath current;
			std::vector<char> data;
			if (CurrentKeymapPath(current) != B_OK
				|| ReadFileBytes(current.Path(), data) != B_OK || !SwapControlAndCommand(data)) {
				ShowError("The key map in use could not be changed.");
				break;
			}
			_UseBytes(data);
			break;
		}
		case kMsgDefaults: {
			for (size_t i = 0; i < fSystemKeymaps.size(); i++) {
				if (strcmp(fSystemKeymaps[i].Leaf(), kDefaultKeymap) == 0) {
					_Use(fSystemKeymaps[i]);
					break;
				}
			}
			break;
		}
		case kMsgRevert:
			if (!fOriginal.empty())
				_UseBytes(fOriginal);
			break;
		case kMsgAnsi:
			_SetIso(false);
			break;
		case kMsgIso:
			_SetIso(true);
			break;
		case kMsgOpen:
			if (fOpenPanel == NULL) {
				BMessenger target(this);
				fOpenPanel = new BFilePanel(B_OPEN_PANEL, &target, NULL, B_FILE_NODE, false);
				BPath folder;
				if (UserKeymapFolder(folder) == B_OK)
					fOpenPanel->SetPanelDirectory(folder.Path());
			}
			fOpenPanel->Show();
			break;
		case kMsgSave:
			if (fSavePanel == NULL) {
				BMessenger target(this);
				fSavePanel = new BFilePanel(B_SAVE_PANEL, &target, NULL, B_FILE_NODE, false);
				BPath folder;
				if (UserKeymapFolder(folder) == B_OK) {
					create_directory(folder.Path(), 0755);
					fSavePanel->SetPanelDirectory(folder.Path());
				}
			}
			fSavePanel->Show();
			break;
		case B_REFS_RECEIVED:
			_Open(message);
			break;
		case B_SAVE_REQUESTED:
			_Save(message);
			break;
		case B_COLORS_UPDATED:
			fKeyboard->Invalidate();
			BWindow::MessageReceived(message);
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


// Makes the key map in this file the one in use, and shows it.
void
KeymapWindow::_Use(const BPath& path)
{
	if (UseKeymapFile(path.Path()) != B_OK) {
		Nocturne::Log::Error("cannot use %s", path.Path());
		ShowError("That file is not a key map, or the key map could not be loaded.");
		return;
	}
	Nocturne::Log::Info("using %s", path.Leaf());
	_Reload();
	_UpdateSwapButton();
	_SelectCurrent();
}


void
KeymapWindow::_UseBytes(const std::vector<char>& data)
{
	if (UseKeymapBytes(data) != B_OK) {
		ShowError("The key map could not be loaded.");
		return;
	}
	_Reload();
	_UpdateSwapButton();
	_SelectCurrent();
}


// Reads the key map in use again, which is what the picture shows.
void
KeymapWindow::_Reload()
{
	BPath current;
	if (CurrentKeymapPath(current) == B_OK)
		fKeymap.SetTo(current.Path());
	else
		fKeymap.SetToDefault();
	if (fKeyboard != NULL)
		fKeyboard->Invalidate();
}


void
KeymapWindow::_UpdateSwapButton()
{
	BPath current;
	std::vector<char> data;
	bool swapped = CurrentKeymapPath(current) == B_OK
		&& ReadFileBytes(current.Path(), data) == B_OK && ShortcutsSwapped(data);
	fSwapButton->SetLabel(swapped ? "Switch shortcut keys to Haiku mode"
		: "Switch shortcut keys to Windows/Linux mode");
}


// Marks the key map in use in the lists, when it is one of them. A list tells the window when its
// selection changes, even when the program changed it, and the window would load the key map
// again, so the lists are quiet while they are set.
void
KeymapWindow::_SelectCurrent()
{
	BString name = CurrentKeymapName();
	int32 systemIndex = -1;
	int32 userIndex = -1;
	for (size_t i = 0; i < fSystemKeymaps.size() && name.Length() > 0; i++) {
		if (name == fSystemKeymaps[i].Leaf()) {
			systemIndex = static_cast<int32>(i);
			break;
		}
	}
	if (systemIndex < 0) {
		for (size_t i = 0; i < fUserKeymaps.size() && name.Length() > 0; i++) {
			if (name == fUserKeymaps[i].Leaf()) {
				userIndex = static_cast<int32>(i);
				break;
			}
		}
	}
	_SetSelection(fSystemList, systemIndex, kMsgSystem);
	_SetSelection(fUserList, userIndex, kMsgUser);
}


void
KeymapWindow::_SetSelection(BListView* list, int32 index, uint32 what)
{
	list->SetSelectionMessage(NULL);
	if (index >= 0) {
		list->Select(index);
		list->ScrollToSelection();
	} else
		list->DeselectAll();
	list->SetSelectionMessage(new BMessage(what));
}


void
KeymapWindow::_SetIso(bool iso)
{
	fKeyboard->SetIso(iso);
	fSettings.SetInt("iso", iso ? 1 : 0);
	fSettings.Save();
}


void
KeymapWindow::_Open(const BMessage* message)
{
	entry_ref ref;
	if (message->FindRef("refs", &ref) != B_OK)
		return;
	BPath path(&ref);
	if (path.InitCheck() != B_OK || strchr(path.Path(), '\'') != NULL) {
		ShowError("That file cannot be used.");
		return;
	}
	_Use(path);
}


// Saves the key map in use under the name the person gave it.
void
KeymapWindow::_Save(const BMessage* message)
{
	entry_ref folder;
	const char* name = NULL;
	if (message->FindRef("directory", &folder) != B_OK
		|| message->FindString("name", &name) != B_OK) {
		return;
	}
	BPath target(&folder);
	target.Append(name);
	BPath current;
	std::vector<char> data;
	if (target.InitCheck() != B_OK || CurrentKeymapPath(current) != B_OK
		|| ReadFileBytes(current.Path(), data) != B_OK
		|| WriteFileBytes(target.Path(), data) != B_OK) {
		Nocturne::Log::Error("cannot save %s", target.Path());
		ShowError("The key map could not be saved.");
		return;
	}
	Nocturne::Log::Info("saved %s", target.Leaf());
	// a key map saved in the user's folder is in the list now
	ListUserKeymaps(fUserKeymaps);
	fUserList->MakeEmpty();
	for (size_t i = 0; i < fUserKeymaps.size(); i++)
		fUserList->AddItem(new BStringItem(fUserKeymaps[i].Leaf()));
	_SelectCurrent();
}
