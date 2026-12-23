/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotWindow.h"

#include <algorithm>
#include <stdio.h>
#include <time.h>

#include <Application.h>
#include <LayoutBuilder.h>
#include <MenuItem.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <SeparatorView.h>

#include "DepotDefs.h"
#include "DepotLoader.h"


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
	BWindow(WindowFrame(), "Depot", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fCatalog(NULL),
	fIcons(NULL),
	fInstalled(NULL),
	fLoading(false)
{
	SetSizeLimits(700, 4000, 460, 4000);

	fSidebar = new SidebarView();
	fGrid = new PackageGridView();
	fScroll = new BScrollView("scroll", fGrid, 0, false, true, B_NO_BORDER);
	fDetail = new DetailStrip();
	// the window opens at the size of the design: what is left of it after the sidebar, the
	// toolbar, the strip and the status line goes to the cards
	BRect frame = WindowFrame();
	fScroll->SetExplicitPreferredSize(BSize(frame.Width() - 200, frame.Height() - 190));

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
	fRefresh = new BButton("refresh", "Refresh", new BMessage(kMsgRefresh));
	fStatus = new BStringView("status", "");

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.AddGroup(B_HORIZONTAL, 12)
			.SetInsets(16, 12, 16, 12)
			.Add(fSearch)
			.Add(fCategoryField)
			.Add(fRefresh)
			.AddGlue()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0)
			.Add(fSidebar)
			.AddGroup(B_VERTICAL, 0)
				.Add(fScroll)
				.Add(fDetail)
			.End()
		.End()
		.Add(new BSeparatorView(B_HORIZONTAL))
		.AddGroup(B_HORIZONTAL, 0)
			.SetInsets(16, 4, 16, 4)
			.Add(fStatus)
			.AddGlue()
		.End();

	fGrid->MakeFocus(true);
	_Load(false);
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
	fRefresh->SetEnabled(false);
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
			break;
		}

		case kMsgRefresh:
			if (!fLoading)
				_Load(true);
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
	fRefresh->SetEnabled(true);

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

	// what each section holds, for the sidebar
	PackageQuery query;
	std::vector<int32> found;
	int32 counts[3];
	for (int32 section = 0; section < 3; section++) {
		query.section = section;
		FindPackages(fCatalog->Packages(), query, *fInstalled, found);
		counts[section] = static_cast<int32>(found.size());
	}
	fSidebar->SetCounts(counts[kSectionFeatured], counts[kSectionAll],
		counts[kSectionInstalled]);

	time_t now = time(NULL);
	char when[32];
	strftime(when, sizeof(when), "%H:%M", localtime(&now));
	BString footer("HaikuPorts \xc2\xb7 loaded ");
	footer << when;
	fSidebar->SetFooter(footer.String());
	_Refilter();
}


void
DepotWindow::_Refilter()
{
	if (fCatalog == NULL)
		return;
	FindPackages(fCatalog->Packages(), fQuery, *fInstalled, fResults);
	fGrid->SetMessage(fResults.empty() ? "No packages match." : "");
	fGrid->SetResults(fResults);

	BString status;
	status << static_cast<int32>(fResults.size()) << " of " << fCatalog->CountPackages()
		<< " packages";
	fStatus->SetText(status.String());
}
