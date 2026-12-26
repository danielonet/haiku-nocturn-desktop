/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotWindow.h"

#include <algorithm>
#include <stdio.h>
#include <time.h>

#include <Application.h>
#include <Alert.h>
#include <AutoLocker.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <PopUpMenu.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollBar.h>
#include <SeparatorView.h>
#include <StringList.h>
#include <package/PackageRoster.h>

#include "DepotDefs.h"
#include "DepotLoader.h"
#include "InstallDetailsWindow.h"
#include "NocturneScreenFit.h"


// The window frame: as large as the design, but never larger than the screen.
static BRect
WindowFrame()
{
	BRect screen = BScreen().Frame();
	float width = std::min(1000.0f, screen.Width() - 20);
	float height = std::min(740.0f, screen.Height() - 60);
	return BRect(screen.left + 20, screen.top + 40, screen.left + 20 + width - 1,
		screen.top + 40 + height - 1);
}


DepotWindow::DepotWindow()
	:
	BWindow(WindowFrame(), "Depot", B_TITLED_WINDOW, B_ASYNCHRONOUS_CONTROLS),
	fCatalog(NULL),
	fIcons(NULL),
	fInstalled(NULL),
	fLoading(false),
	fRefreshingRepositories(false),
	fInstalling(false)
{
	// the limits are set by hand: with automatic ones the window would be fitted to its contents
	// again whenever the details strip folds or opens
	SetSizeLimits(900, 4000, 520, 4000);

	fHeader = new HeaderView();
	fHeader->SetKinds(fQuery.kinds);
	fGrid = new PackageGridView();
	fScroll = new BScrollView("scroll", fGrid, 0, false, true, B_NO_BORDER);
	// the strip floats over the bottom of the cards: it is a child of the grid
	fDetail = new DetailStrip(BRect(0, 0, 100, kDetailFoldedHeight - 1));
	fGrid->SetOverlay(fDetail);

	fSearch = new BTextControl("search", "Search:", "", NULL);
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetExplicitMinSize(BSize(260, B_SIZE_UNSET));

	BPopUpMenu* menu = new BPopUpMenu("category");
	BMessage* all = new BMessage(kMsgCategory);
	all->AddString("category", "");
	BMenuItem* allItem = new BMenuItem("All categories", all);
	menu->AddItem(allItem);
	allItem->SetMarked(true);
	menu->AddSeparatorItem();
	for (int32 i = 0; i < CountCategories(); i++) {
		BMessage* message = new BMessage(kMsgCategory);
		message->AddString("category", CategoryCode(i));
		menu->AddItem(new BMenuItem(CategoryTitle(CategoryCode(i)), message));
	}
	fCategoryField = new BMenuField("categoryField", "Category:", menu);

	fMenuBar = new BMenuBar("menubar");
	BMenu* tools = new BMenu("Tools");
	fRefreshItem = new BMenuItem("Refresh package list", new BMessage(kMsgRefresh), 'R');
	tools->AddItem(fRefreshItem);
	tools->AddItem(new BMenuItem("Check for updates" B_UTF8_ELLIPSIS,
		new BMessage(kMsgCheckUpdates)));
	tools->AddSeparatorItem();
	tools->AddItem(new BMenuItem("Quit", new BMessage(B_QUIT_REQUESTED), 'Q'));
	fMenuBar->AddItem(tools);

	fRepositoriesMenu = new BMenu("Repositories");
	fMenuBar->AddItem(fRepositoriesMenu);
	_BuildRepositoriesMenu();

	// what the list shows: the same choices as the Show menu of the old HaikuDepot
	BMenu* show = new BMenu("Show");
	const char* const kindNames[4] = {"Applications", "Libraries and tools", "Development files",
		"Debug information"};
	for (int32 kind = 0; kind < 4; kind++) {
		BMessage* message = new BMessage(kMsgShowKind);
		message->AddInt32("kind", kind);
		fKindItems[kind] = new BMenuItem(kindNames[kind], message);
		fKindItems[kind]->SetMarked((fQuery.kinds & (1 << kind)) != 0);
		show->AddItem(fKindItems[kind]);
	}
	show->AddSeparatorItem();
	fNativeItem = new BMenuItem("Native applications only", new BMessage(kMsgShowNative));
	show->AddItem(fNativeItem);
	fMenuBar->AddItem(show);
	fStatus = new BStringView("status", "");

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(fMenuBar)
		.Add(fHeader)
		.AddGroup(B_HORIZONTAL, 12)
			.SetInsets(16, 12, 16, 12)
			.Add(fSearch)
			.Add(fCategoryField)
			.AddGlue()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.Add(fScroll)
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0)
			.SetInsets(16, 4, 16, 4)
			.Add(fStatus)
			.AddGlue()
		.End();

	fGrid->MakeFocus(true);
	_Load(false);

	Nocturne::FitWindowToScreen(this);
}


DepotWindow::~DepotWindow()
{
	delete fCatalog;
	delete fIcons;
	delete fInstalled;
}


bool
DepotWindow::QuitRequested()
{
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
DepotWindow::_Load(bool force)
{
	fLoading = true;
	fRefreshItem->SetEnabled(false);
	fStatus->SetText("Loading\xe2\x80\xa6");
	fGrid->SetMessage("Loading\xe2\x80\xa6");
	DepotLoader::Start(BMessenger(this), force);
}


void
DepotWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgLoadStatus:
		{
			const char* text;
			if (fLoading && message->FindString("text", &text) == B_OK) {
				fStatus->SetText(text);
				fGrid->SetMessage(text);
			}
			break;
		}

		case kMsgLoaded:
			_Loaded(message);
			break;

		case kMsgSection:
		{
			int32 section;
			if (message->FindInt32("section", &section) == B_OK) {
				fQuery.section = section;
				fHeader->SelectSection(section);
				_Refilter();
			}
			break;
		}

		case kMsgSearch:
			fQuery.text = fSearch->Text();
			_Refilter();
			break;

		case kMsgCategory:
		{
			const char* category;
			if (message->FindString("category", &category) == B_OK) {
				fQuery.category = category;
				_Refilter();
			}
			break;
		}

		case kMsgSelect:
		{
			int32 package;
			if (message->FindInt32("package", &package) == B_OK)
				fDetail->Show(package);
			// a pick of the user opens the details again
			bool user;
			if (message->FindBool("user", &user) == B_OK && user)
				fDetail->SetFolded(false);
			break;
		}

		case kMsgFold:
			fDetail->SetFolded(true);
			break;

		case kMsgRefresh:
			if (!fLoading)
				_Load(true);
			break;

		case kMsgRefreshRepositories:
			if (!fRefreshingRepositories) {
				fRefreshingRepositories = true;
				fRefreshRepositoriesItem->SetEnabled(false);
				fStatus->SetText("Refreshing the repositories\xe2\x80\xa6");
				DepotLoader::RefreshRepositories(BMessenger(this));
			}
			break;

		case kMsgRepositoriesRefreshed:
		{
			fRefreshingRepositories = false;
			fRefreshRepositoriesItem->SetEnabled(true);
			int32 result;
			if (message->FindInt32("result", &result) == B_OK && result == B_OK) {
				_BuildRepositoriesMenu();
				// the installed packages may have changed with them
				if (!fLoading)
					_Load(false);
			} else
				fStatus->SetText("The repositories could not be refreshed.");
			break;
		}

		case kMsgManageRepositories:
			_LaunchApplication("application/x-vnd.Haiku-Repositories", NULL);
			break;

		case kMsgCheckUpdates:
			_LaunchApplication("application/x-vnd.Nocturne-Updates",
				"application/x-vnd.haiku-softwareupdater");
			break;

		case kMsgShowKind:
		{
			int32 kind;
			if (message->FindInt32("kind", &kind) == B_OK && kind >= 0 && kind < 4)
				_ToggleKind(kind);
			break;
		}

		case kMsgInstall:
		{
			int32 index = fDetail->PackageIndex();
			if (fCatalog != NULL && index >= 0)
				_Change(fCatalog->PackageAt(index).name.String(), false);
			break;
		}

		case kMsgUninstall:
		{
			int32 index = fDetail->PackageIndex();
			if (fInstalling || fCatalog == NULL || index < 0)
				break;
			BString text("Uninstall ");
			text << fCatalog->PackageAt(index).title << "?\n\nThe package "
				<< fCatalog->PackageAt(index).name
				<< " is removed. Packages that need it may stop working.";
			BAlert* alert = new BAlert("uninstall", text.String(), "Cancel", "Uninstall", NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			// the package is named in the answer: the pick may change while the alert is open
			BMessage* answer = new BMessage(kMsgUninstallConfirmed);
			answer->AddString("package", fCatalog->PackageAt(index).name);
			alert->Go(new BInvoker(answer, BMessenger(this)));
			break;
		}

		case kMsgUninstallConfirmed:
		{
			int32 button;
			const char* name;
			if (message->FindInt32("which", &button) == B_OK && button == 1
				&& message->FindString("package", &name) == B_OK) {
				_Change(name, true);
			}
			break;
		}

		case kMsgInstallLine:
			_InstallLine(message);
			break;

		case kMsgInstallFiles:
		{
			BMessage files(kMsgDetailsState);
			BString file;
			for (int32 i = 0; message->FindString("file", i, &file) == B_OK; i++) {
				fFiles.push_back(file);
				files.AddString("file", file);
			}
			if (fDetailsWindow.IsValid())
				fDetailsWindow.SendMessage(&files);
			break;
		}

		case kMsgDetails:
			_ShowDetails();
			break;

		case kMsgInstallDone:
			_Installed(message);
			break;

		case kMsgShowNative:
			fQuery.nativeOnly = !fQuery.nativeOnly;
			fNativeItem->SetMarked(fQuery.nativeOnly);
			_Refilter();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
DepotWindow::_Loaded(BMessage* message)
{
	fLoading = false;
	fRefreshItem->SetEnabled(true);

	const char* error;
	if (message->FindString("error", &error) == B_OK) {
		fStatus->SetText("");
		fGrid->SetMessage(error);
		return;
	}

	PackageCatalog* catalog = NULL;
	IconArchive* icons = NULL;
	std::set<BString>* installed = NULL;
	message->FindPointer("catalog", reinterpret_cast<void**>(&catalog));
	message->FindPointer("icons", reinterpret_cast<void**>(&icons));
	message->FindPointer("installed", reinterpret_cast<void**>(&installed));
	if (catalog == NULL || icons == NULL || installed == NULL) {
		delete catalog;
		delete icons;
		delete installed;
		return;
	}

	// the views let go of the old lists before they are deleted
	fGrid->SetSource(NULL, NULL, NULL);
	fDetail->SetSource(NULL, NULL, NULL);
	delete fCatalog;
	delete fIcons;
	delete fInstalled;
	fCatalog = catalog;
	fIcons = icons;
	fInstalled = installed;
	fGrid->SetSource(fCatalog, fIcons, fInstalled);
	fDetail->SetSource(fCatalog, fIcons, fInstalled);

	time_t now = time(NULL);
	char when[32];
	strftime(when, sizeof(when), "%H:%M", localtime(&now));
	BString subtitle;
	char count[16];
	FormatCount(fCatalog->CountPackages(), count, sizeof(count));
	subtitle << count << " packages \xc2\xb7 synced " << when;
	fHeader->SetSubtitle(subtitle.String());
	_Refilter();
}


// What each section holds and how many packages each kind has, with the choices of the Show
// menu, for the tiles in the header.
void
DepotWindow::_UpdateCounts()
{
	PackageQuery query;
	query.kinds = fQuery.kinds;
	query.nativeOnly = fQuery.nativeOnly;
	std::vector<int32> found;
	int32 sections[3];
	for (int32 section = 0; section < 3; section++) {
		query.section = section;
		FindPackages(fCatalog->Packages(), query, *fInstalled, found);
		sections[section] = static_cast<int32>(found.size());
	}

	// a kind counts its packages whether it is shown or not, so a tile that is off says what
	// switching it on would add
	int32 kinds[4];
	query.section = kSectionAll;
	for (int32 kind = 0; kind < 4; kind++) {
		query.kinds = 1 << kind;
		FindPackages(fCatalog->Packages(), query, *fInstalled, found);
		kinds[kind] = static_cast<int32>(found.size());
	}
	fHeader->SetCounts(fCatalog->CountPackages(), sections, kinds);
}


// Installs the package, or removes it.
void
DepotWindow::_Change(const char* name, bool remove)
{
	if (fInstalling)
		return;
	fInstalling = true;
	fProgress.Start(name, remove);
	fFiles.clear();
	if (fDetailsWindow.IsValid()) {
		BMessage reset(kMsgDetailsState);
		reset.AddBool("reset", true);
		InstallDetailsWindow::AddState(&reset, fProgress);
		fDetailsWindow.SendMessage(&reset);
	}
	fDetail->SetBusy(true, remove);
	BString text(remove ? "Removing " : "Installing ");
	text << name << B_UTF8_ELLIPSIS;
	fStatus->SetText(text.String());
	DepotLoader::ChangePackage(BMessenger(this), name, remove);
}


// A line pkgman printed: the log and the step it is at, for the Details window.
void
DepotWindow::_InstallLine(BMessage* message)
{
	BString line;
	if (message->FindString("line", &line) != B_OK)
		return;
	fProgress.Feed(line);
	if (fDetailsWindow.IsValid()) {
		BMessage state(kMsgDetailsState);
		InstallDetailsWindow::AddState(&state, fProgress);
		state.AddString("line", fProgress.Lines().back());
		fDetailsWindow.SendMessage(&state);
	}
}


// Opens the Details window, or brings it forward, and tells it everything so far.
void
DepotWindow::_ShowDetails()
{
	if (!fDetailsWindow.IsValid()) {
		InstallDetailsWindow* window = new InstallDetailsWindow(Frame());
		fDetailsWindow = BMessenger(window);
		window->Show();
		BMessage everything(kMsgDetailsState);
		everything.AddBool("reset", true);
		InstallDetailsWindow::AddState(&everything, fProgress);
		for (size_t i = 0; i < fProgress.Lines().size(); i++)
			everything.AddString("line", fProgress.Lines()[i]);
		for (size_t i = 0; i < fFiles.size(); i++)
			everything.AddString("file", fFiles[i]);
		fDetailsWindow.SendMessage(&everything);
		return;
	}
	BLooper* looper = NULL;
	fDetailsWindow.Target(&looper);
	if (looper != NULL) {
		AutoLocker<BLooper> locker(looper);
		BWindow* window = dynamic_cast<BWindow*>(looper);
		if (locker.IsLocked() && window != NULL)
			window->Activate();
	}
}


void
DepotWindow::_Installed(BMessage* message)
{
	fInstalling = false;
	fDetail->SetBusy(false);

	BString name;
	int32 result = B_ERROR;
	bool remove = false;
	BString output;
	message->FindString("package", &name);
	message->FindInt32("result", &result);
	message->FindBool("remove", &remove);
	message->FindString("output", &output);

	fProgress.Finish(result == B_OK);
	if (fDetailsWindow.IsValid()) {
		BMessage state(kMsgDetailsState);
		InstallDetailsWindow::AddState(&state, fProgress);
		fDetailsWindow.SendMessage(&state);
	}

	BString text;
	if (result != B_OK || fInstalled == NULL) {
		text << name << (remove ? " could not be removed" : " could not be installed");
		if (output.Length() > 0)
			text << ": " << output;
		fStatus->SetText(text.String());
		return;
	}

	// the packages it needed or left are not in the set: they show after the next refresh
	if (remove)
		fInstalled->erase(name);
	else
		fInstalled->insert(name);
	fGrid->Invalidate();
	fDetail->UpdateInstallButton();
	_Refilter();
	text << name << (remove ? " is removed." : " is installed.");
	fStatus->SetText(text.String());
}


void
DepotWindow::_ToggleKind(int32 kind)
{
	fQuery.kinds ^= 1 << kind;
	fKindItems[kind]->SetMarked((fQuery.kinds & (1 << kind)) != 0);
	fHeader->SetKinds(fQuery.kinds);
	_Refilter();
}


void
DepotWindow::_BuildRepositoriesMenu()
{
	for (;;) {
		BMenuItem* item = fRepositoriesMenu->RemoveItem(static_cast<int32>(0));
		if (item == NULL)
			break;
		delete item;
	}
	fRepositoriesMenu->AddItem(new BMenuItem("Manage repositories" B_UTF8_ELLIPSIS,
		new BMessage(kMsgManageRepositories)));
	fRefreshRepositoriesItem = new BMenuItem("Refresh repositories",
		new BMessage(kMsgRefreshRepositories));
	fRefreshRepositoriesItem->SetEnabled(!fRefreshingRepositories);
	fRepositoriesMenu->AddItem(fRefreshRepositoriesItem);

	// the ones that are set up, for a look
	BStringList names;
	BPackageKit::BPackageRoster roster;
	if (roster.GetRepositoryNames(names) == B_OK && names.CountStrings() > 0) {
		fRepositoriesMenu->AddSeparatorItem();
		for (int32 i = 0; i < names.CountStrings(); i++) {
			BMenuItem* item = new BMenuItem(names.StringAt(i).String(), NULL);
			item->SetEnabled(false);
			fRepositoriesMenu->AddItem(item);
		}
	}
}


// Starts the application with the signature, or the fallback when it is not there. One that is
// running already counts as started.
void
DepotWindow::_LaunchApplication(const char* signature, const char* fallback)
{
	status_t status = be_roster->Launch(signature);
	if (status != B_OK && status != B_ALREADY_RUNNING && fallback != NULL)
		status = be_roster->Launch(fallback);
	if (status != B_OK && status != B_ALREADY_RUNNING)
		fStatus->SetText("That application could not be started.");
}


void
DepotWindow::_Refilter()
{
	if (fCatalog == NULL)
		return;
	_UpdateCounts();
	FindPackages(fCatalog->Packages(), fQuery, *fInstalled, fResults);
	fGrid->SetMessage(fResults.empty() ? "No packages match." : "");
	fGrid->SetResults(fResults);

	char shown[16];
	char total[16];
	FormatCount(static_cast<int32>(fResults.size()), shown, sizeof(shown));
	FormatCount(fCatalog->CountPackages(), total, sizeof(total));
	BString status;
	status << shown << " of " << total << " packages";
	fStatus->SetText(status.String());
}
