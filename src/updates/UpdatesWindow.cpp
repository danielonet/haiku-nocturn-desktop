/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesWindow.h"

#include <algorithm>
#include <vector>

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <CheckBox.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <Invoker.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <PopUpMenu.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SeparatorView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include "NocturneScreenFit.h"
#include "NocturneUpdates.h"
#include "UpdatesDefs.h"
#include "UpdatesJobs.h"

using namespace Nocturne;


// The window frame: as large as the design, but never larger than the screen.
BRect
WindowFrame()
{
	BRect screen = BScreen().Frame();
	float width = std::min(1040.0f, screen.Width() - 20);
	float height = std::min(700.0f, screen.Height() - 60);
	return BRect(screen.left + 10, screen.top + 30, screen.left + 10 + width - 1,
		screen.top + 30 + height - 1);
}


UpdatesWindow::UpdatesWindow()
	:
	BWindow(WindowFrame(), "Updates", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_ASYNCHRONOUS_CONTROLS),
	fState(kStateChecking),
	fDownloaded(0),
	fTotal(0),
	fInstalledCount(0)
{
	SetSizeLimits(860, 4000, 520, 4000);

	fCheckAgain = new BButton("check", "Check for updates", new BMessage(kMsgCheck));
	fHeader = new HeaderView(fCheckAgain);
	fChips = new ChipsView();
	fCards = new CardsView();
	fScroll = new BScrollView("scroll", fCards, 0, false, true, B_NO_BORDER);

	fSearch = new BTextControl("search", "Search:", "", NULL);
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	fSearch->SetExplicitMaxSize(BSize(260, B_SIZE_UNSET));

	BGroupView* tabRow = new BGroupView(B_HORIZONTAL, 8);
	tabRow->GroupLayout()->SetInsets(0, 0, kMargin, 0);
	tabRow->AddChild(fChips);
	tabRow->AddChild(fSearch);

	fUpdateAll = new BButton("updateAll", "Update All", new BMessage(kMsgUpdateAll));

	BPopUpMenu* sortMenu = new BPopUpMenu("sort");
	const char* const sortNames[] = {"Priority", "Name", "Kind"};
	for (int32 i = 0; i < 3; i++) {
		BMessage* message = new BMessage(kMsgSort);
		message->AddInt32("sort", i);
		BMenuItem* item = new BMenuItem(sortNames[i], message);
		sortMenu->AddItem(item);
		if (i == kSortPriority)
			item->SetMarked(true);
	}
	BMenuField* sortField = new BMenuField("sortField", "Sort:", sortMenu);
	fRestartOnly = new BCheckBox("restartOnly", "Show restart required only",
		new BMessage(kMsgRestartOnly));

	// the buttons stay on the left, as on every Nocturne window
	BGroupView* toolbar = new BGroupView(B_HORIZONTAL, 8);
	toolbar->GroupLayout()->SetInsets(kMargin, 4, kMargin, 8);
	toolbar->AddChild(fUpdateAll);
	toolbar->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	toolbar->AddChild(sortField);
	toolbar->AddChild(fRestartOnly);

	fSelectedText = new BStringView("selected", "");
	fUpdateSelected = new BButton("updateSelected", "Update All Selected",
		new BMessage(kMsgUpdateSelected));
	fUpdateSelected->MakeDefault(true);
	fPostpone = new BButton("postpone", "Cancel / Postpone", new BMessage(kMsgPostpone));
	fAutoRestart = new BCheckBox("autoRestart", "Automatically restart when finished",
		NULL);

	BGroupView* footer = new BGroupView(B_HORIZONTAL, 12);
	footer->GroupLayout()->SetInsets(kMargin, 10, kMargin, 10);
	footer->AddChild(fSelectedText);
	footer->AddChild(fUpdateSelected);
	footer->AddChild(fPostpone);
	footer->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	footer->AddChild(fAutoRestart);

	BGroupLayout* root = new BGroupLayout(B_VERTICAL, 0);
	SetLayout(root);
	root->AddView(fHeader);
	root->AddView(new BSeparatorView(B_HORIZONTAL));
	root->AddView(tabRow);
	root->AddView(toolbar);
	root->AddView(fScroll);
	root->AddView(new BSeparatorView(B_HORIZONTAL));
	root->AddView(footer);

	_StartCheck();

	Nocturne::FitWindowToScreen(this);
}


bool
UpdatesWindow::QuitRequested()
{
	if (fState == kStateInstalling) {
		BAlert* alert = new BAlert("Updates", "Updates are being installed. Wait until they "
			"are done before closing this window.", "OK");
		alert->Go(NULL);
		return false;
	}
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
UpdatesWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgCheck:
			if (fState != kStateInstalling)
				_StartCheck();
			break;

		case kMsgChecked:
			_Checked(message);
			break;

		case kMsgFilter: {
			int32 filter = kFilterAll;
			message->FindInt32("filter", &filter);
			fCards->SetFilter(filter);
			break;
		}

		case kMsgSearch:
			fCards->SetSearch(fSearch->Text());
			break;

		case kMsgSort: {
			int32 sort = kSortPriority;
			message->FindInt32("sort", &sort);
			fCards->SetSort(sort);
			break;
		}

		case kMsgRestartOnly:
			fCards->SetRestartOnly(fRestartOnly->Value() == B_CONTROL_ON);
			break;

		case kMsgSelection:
			_UpdateFooter();
			break;

		case kMsgPostpone:
			PostMessage(B_QUIT_REQUESTED);
			break;

		case kMsgUpdateAll:
			_StartInstall(_Names(false));
			break;

		case kMsgUpdateSelected:
			_StartInstall(_Names(true));
			break;

		case kMsgUpdateOne: {
			BString name;
			if (message->FindString("name", &name) == B_OK && fState == kStateReady) {
				std::vector<BString> names(1, name);
				_StartInstall(names);
			}
			break;
		}

		case kMsgLine: {
			BString line;
			if (message->FindString("line", &line) == B_OK)
				_HandleLine(line);
			break;
		}

		case kMsgInstallDone: {
			int32 result = -1;
			message->FindInt32("result", &result);
			_InstallDone(result);
			break;
		}

		case kMsgRestartNow: {
			int32 which = 0;
			if (message->FindInt32("which", &which) == B_OK && which == 1) {
				Nocturne::Log::Info("restarting after the updates");
				system("shutdown -r");
			}
			break;
		}

		default:
			BWindow::MessageReceived(message);
	}
}


std::vector<BString>
UpdatesWindow::_Names(bool selectedOnly)
{
	std::vector<BString> names;
	std::vector<Card*>& cards = fCards->Cards();
	for (size_t i = 0; i < cards.size(); i++) {
		bool open = cards[i]->state == kCardIdle || cards[i]->state == kCardFailed;
		if (open && (!selectedOnly || cards[i]->selected))
			names.push_back(cards[i]->item.name);
	}
	return names;
}


void
UpdatesWindow::_StartCheck()
{
	fState = kStateChecking;
	_UpdateHeader();
	CheckJob* job = new CheckJob;
	job->target = BMessenger(this);
	thread_id thread = spawn_thread(CheckThread, "check", B_LOW_PRIORITY, job);
	if (thread < 0) {
		delete job;
		fState = kStateReady;
		_UpdateHeader();
		return;
	}
	resume_thread(thread);
}


void
UpdatesWindow::_Checked(BMessage* message)
{
	std::vector<UpdateItem>* items = NULL;
	message->FindPointer("items", reinterpret_cast<void**>(&items));
	int32 status = B_ERROR;
	message->FindInt32("status", &status);
	message->FindString("error", &fError);
	fState = kStateReady;
	if (items == NULL)
		return;

	if (status == B_OK) {
		fCards->SetItems(*items);
		SaveUpdateState(static_cast<int32>(items->size()));
		fCheckedAt = time(NULL);
		fInstalledCount = 0;
	}
	delete items;
	_UpdateHeader();
}


void
UpdatesWindow::_StartInstall(const std::vector<BString>& names)
{
	if (names.empty() || fState != kStateReady)
		return;
	BString command("pkgman update -y");
	fInstallNames.clear();
	for (size_t i = 0; i < names.size(); i++) {
		command << " " << names[i];
		fInstallNames.insert(names[i]);
		Card* card = fCards->Find(names[i]);
		if (card != NULL)
			card->state = kCardQueued;
	}
	command << " 2>&1";
	fDownloaded = 0;
	fTotal = static_cast<int32>(names.size());
	fCurrentName = "";
	fState = kStateInstalling;
	_UpdateHeader();
	fCards->Invalidate();

	InstallJob* job = new InstallJob;
	job->target = BMessenger(this);
	job->command = command;
	thread_id thread = spawn_thread(InstallThread, "install", B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		delete job;
		_InstallDone(-1);
		return;
	}
	resume_thread(thread);
}


void
UpdatesWindow::_HandleLine(const BString& line)
{
	fLastLine = line;
	fLastLine.Trim();
	BString name;
	if (ParseDownloadedPackage(line.String(), name)) {
		Card* card = fCards->Find(name);
		if (card != NULL && card->state != kCardInstalled)
			card->state = kCardDownloaded;
		fDownloaded++;
		fCurrentName = name;
		fCards->Invalidate();
	} else {
		// a package that pkgman adds to the plan, such as one the chosen package needs
		int32 at = fLastLine.FindFirst("upgrade package ");
		if (at >= 0) {
			BString rest;
			fLastLine.CopyInto(rest, at + 16, fLastLine.Length());
			int32 dash = rest.FindFirst('-');
			if (dash > 0) {
				rest.Truncate(dash);
				if (fInstallNames.insert(rest).second) {
					fTotal++;
					Card* card = fCards->Find(rest);
					if (card != NULL)
						card->state = kCardQueued;
				}
			}
		}
	}
	_UpdateHeader();
}


void
UpdatesWindow::_InstallDone(int32 result)
{
	fState = kStateReady;
	std::vector<Card*>& cards = fCards->Cards();
	bool failed = result != 0;
	bool restart = false;
	for (size_t i = 0; i < cards.size(); i++) {
		if (cards[i]->state == kCardQueued || cards[i]->state == kCardDownloaded) {
			cards[i]->state = failed ? kCardFailed : kCardInstalled;
			if (!failed) {
				fInstalledCount++;
				cards[i]->selected = false;
				restart = restart || cards[i]->item.needsRestart;
			}
		}
	}
	if (failed)
		fError = fLastLine.Length() > 0 ? fLastLine : BString("pkgman stopped.");
	else
		fError = "";

	int32 remaining = 0;
	for (size_t i = 0; i < cards.size(); i++) {
		if (cards[i]->state != kCardInstalled)
			remaining++;
	}
	SaveUpdateState(remaining);
	fInstallFailed = failed;
	fCards->Invalidate();
	_UpdateHeader();

	if (!failed && restart && fAutoRestart->Value() == B_CONTROL_ON) {
		// the person asked for it, but a restart closes everything: ask once more
		BAlert* alert = new BAlert("Updates", "The updates are installed. Restart the "
			"computer now to finish them?", "Later", "Restart");
		alert->Go(new BInvoker(new BMessage(kMsgRestartNow), BMessenger(this)));
	}
}


void
UpdatesWindow::_UpdateFooter()
{
	std::vector<Card*>& cards = fCards->Cards();
	int32 selected = 0;
	for (size_t i = 0; i < cards.size(); i++) {
		bool open = cards[i]->state == kCardIdle || cards[i]->state == kCardFailed;
		if (open && cards[i]->selected)
			selected++;
	}
	BString text;
	text << selected << (selected == 1 ? " update selected" : " updates selected");
	fSelectedText->SetText(text.String());

	BString label("Update All Selected");
	if (selected > 0)
		label << " (" << selected << ")";
	fUpdateSelected->SetLabel(label.String());
	fUpdateSelected->SetEnabled(fState == kStateReady && selected > 0);
	fPostpone->SetEnabled(fState != kStateInstalling);
}


void
UpdatesWindow::_UpdateHeader()
{
	std::vector<Card*>& cards = fCards->Cards();
	int32 waiting = 0;
	int32 restart = 0;
	int32 open = 0;
	int32 perKind[kUpdateOther + 1] = {0, 0, 0, 0, 0};
	for (size_t i = 0; i < cards.size(); i++) {
		if (cards[i]->state == kCardInstalled)
			continue;
		waiting++;
		perKind[cards[i]->item.kind]++;
		if (cards[i]->state == kCardIdle || cards[i]->state == kCardFailed)
			open++;
	}
	for (size_t i = 0; i < cards.size(); i++) {
		if (cards[i]->item.needsRestart
			&& (cards[i]->state == kCardInstalled || fState == kStateInstalling))
			restart++;
	}
	fHeader->SetCounts(waiting, perKind);
	fChips->SetCounts(waiting, perKind);

	BString title;
	BString subtitle;
	float progress = -1;
	if (fState == kStateChecking) {
		title = "Checking for updates" B_UTF8_ELLIPSIS;
		subtitle = "Asking the package repositories";
	} else if (fState == kStateInstalling) {
		title = "Installing updates";
		subtitle << "Downloaded " << fDownloaded << " of " << fTotal;
		if (fCurrentName.Length() > 0)
			subtitle << " " B_UTF8_ELLIPSIS " " << fCurrentName;
		progress = fTotal > 0 ? static_cast<float>(fDownloaded) / fTotal : 0;
	} else if (fError.Length() > 0 && (cards.empty() || fInstallFailed)) {
		title = fInstallFailed ? "Some updates did not install"
			: "Could not check for updates";
		subtitle = fError;
	} else if (fInstalledCount > 0 && waiting == 0) {
		title = "Everything is up to date";
		subtitle << fInstalledCount << (fInstalledCount == 1 ? " package" : " packages")
			<< " updated";
		if (restart > 0)
			subtitle << ". Restart to finish the system update.";
	} else if (cards.empty()) {
		title = "Everything is up to date";
		subtitle = _CheckedText();
	} else {
		title << waiting << (waiting == 1 ? " update available" : " updates available");
		subtitle = _CheckedText();
		if (restart > 0)
			subtitle << " " B_UTF8_ELLIPSIS " restart needed after the system update";
	}
	fHeader->SetText(title.String(), subtitle.String(), progress);

	BString all("Update All");
	if (open > 0)
		all << " (" << open << ")";
	fUpdateAll->SetLabel(all.String());
	fUpdateAll->SetEnabled(fState == kStateReady && open > 0);
	fCheckAgain->SetEnabled(fState != kStateInstalling);
	_UpdateFooter();
}


BString
UpdatesWindow::_CheckedText() const
{
	if (fCheckedAt == 0)
		return BString("Not checked yet");
	char buffer[32];
	strftime(buffer, sizeof(buffer), "%H:%M", localtime(&fCheckedAt));
	BString text("Last checked: Today at ");
	text << buffer;
	return text;
}
