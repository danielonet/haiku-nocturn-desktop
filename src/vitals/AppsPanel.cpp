/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "AppsPanel.h"

#include <ctype.h>
#include <stdio.h>

#include <Alert.h>
#include <GroupLayout.h>
#include <Invoker.h>
#include <LayoutBuilder.h>
#include <OS.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <Window.h>

#include "AppItem.h"
#include "NocturneFormat.h"
#include "VitalsDefs.h"


using namespace Nocturne;


namespace {

// The boot volume is the one the package manager works on.
const char* const kBootRoot = "/boot";


struct ScanRequest {
	BMessenger	target;
	BString		root;
	int32		serial;
};


int32
ScanThread(void* data)
{
	ScanRequest* request = static_cast<ScanRequest*>(data);
	std::vector<InstalledPackage>* packages = new std::vector<InstalledPackage>;
	ScanPackages(request->root.String(), *packages);
	BMessage done(kMsgAppsScanned);
	done.AddInt32("serial", request->serial);
	done.AddPointer("packages", packages);
	if (request->target.SendMessage(&done) != B_OK)
		delete packages;
	delete request;
	return B_OK;
}


struct PlanRequest {
	BMessenger	target;
	BString		name;
};


// What the package manager says it would do when the package is removed: the lines between
// "The following changes will be made:" and the question. Empty when it says something else.
BString
PlanText(const BString& output)
{
	int32 start = output.FindFirst("The following changes will be made:");
	if (start < 0)
		return "";
	int32 end = output.FindFirst("Continue?", start);
	if (end < 0)
		end = output.Length();
	BString plan;
	output.CopyInto(plan, start, end - start);
	return plan.Trim();
}


BString
RunCommand(const BString& command)
{
	BString output;
	FILE* pipe = popen(command.String(), "r");
	if (pipe == NULL)
		return output;
	char buffer[512];
	for (;;) {
		size_t size = fread(buffer, 1, sizeof(buffer) - 1, pipe);
		if (size == 0)
			break;
		buffer[size] = '\0';
		output << buffer;
	}
	pclose(pipe);
	return output;
}


int32
PlanThread(void* data)
{
	PlanRequest* request = static_cast<PlanRequest*>(data);
	BString command("echo n | pkgman uninstall '");
	command << request->name << "' 2>&1";
	BString output = RunCommand(command);
	BMessage planned(kMsgUninstallPlanned);
	planned.AddString("package", request->name);
	planned.AddString("plan", PlanText(output));
	output.Trim();
	int32 lineStart = output.FindLast('\n');
	BString last;
	output.CopyInto(last, lineStart + 1, output.Length() - lineStart - 1);
	planned.AddString("output", last);
	request->target.SendMessage(&planned);
	delete request;
	return B_OK;
}


int32
UninstallThread(void* data)
{
	PlanRequest* request = static_cast<PlanRequest*>(data);
	BString command("pkgman uninstall -y '");
	command << request->name << "' 2>&1";
	BString output = RunCommand(command);
	output.Trim();
	int32 lineStart = output.FindLast('\n');
	BString last;
	output.CopyInto(last, lineStart + 1, output.Length() - lineStart - 1);
	BMessage done(kMsgUninstallDone);
	done.AddString("package", request->name);
	done.AddBool("ok", output.FindFirst("Done.") >= 0);
	done.AddString("output", last);
	request->target.SendMessage(&done);
	delete request;
	return B_OK;
}


struct CleanupRequest {
	BMessenger				target;
	BString					root;
	bool					plan;
	std::vector<BString>	paths;
};


int32
CleanupThread(void* data)
{
	CleanupRequest* request = static_cast<CleanupRequest*>(data);
	if (request->plan) {
		CleanupPlan* plan = new CleanupPlan;
		PlanCleanup(request->root.String(), plan);
		BMessage planned(kMsgCleanupPlanned);
		planned.AddPointer("plan", plan);
		if (request->target.SendMessage(&planned) != B_OK)
			delete plan;
	} else {
		off_t freed = 0;
		for (size_t i = 0; i < request->paths.size(); i++) {
			freed += TreeSize(request->paths[i].String());
			RemoveTree(request->paths[i].String());
		}
		BMessage done(kMsgCleanupDone);
		done.AddInt64("freed", freed);
		request->target.SendMessage(&done);
	}
	delete request;
	return B_OK;
}


void
Start(thread_func function, void* request, const char* name)
{
	thread_id thread = spawn_thread(function, name, B_LOW_PRIORITY, request);
	if (thread >= 0)
		resume_thread(thread);
}


// The names of packages go into a shell command: they are plain, anything else is not started.
bool
PlainName(const char* name)
{
	if (*name == '\0')
		return false;
	for (const char* c = name; *c != '\0'; c++) {
		if (!isalnum(static_cast<unsigned char>(*c)) && *c != '_' && *c != '-' && *c != '+'
			&& *c != '.') {
			return false;
		}
	}
	return true;
}

}	// namespace


AppsPanel::AppsPanel()
	:
	BView("apps", 0),
	fSerial(0),
	fBusy(false)
{
	fTitle = new BStringView("appsTitle", "Applications");
	BFont bold(be_bold_font);
	fTitle->SetFont(&bold);
	fStatus = new BStringView("appsStatus", "");
	fStatus->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);

	fList = new BListView("appsList");
	fList->SetFont(be_plain_font);
	fList->SetSelectionMessage(new BMessage(kMsgAppPicked));
	BScrollView* scroll = new BScrollView("appsScroll", fList, 0, false, true);

	fUninstall = new BButton("Uninstall", new BMessage(kMsgUninstallApp));
	fCleanup = new BButton("Clean up" B_UTF8_ELLIPSIS, new BMessage(kMsgCleanup));

	BGroupLayout* layout = new BGroupLayout(B_VERTICAL, 8);
	layout->SetInsets(0);
	SetLayout(layout);
	BLayoutBuilder::Group<>(layout)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(fTitle)
			.AddGlue()
			.Add(fStatus)
		.End()
		.Add(new AppHeader())
		.Add(scroll)
		.AddGroup(B_HORIZONTAL, 8)
			.Add(fUninstall)
			.Add(fCleanup)
			.AddGlue()
		.End();
	_UpdateButtons();
}


void
AppsPanel::AttachedToWindow()
{
	fList->SetTarget(this);
	fUninstall->SetTarget(this);
	fCleanup->SetTarget(this);
}


void
AppsPanel::SetVolume(const char* root, const char* name)
{
	fRoot = root;
	fVolume = name;
	_Rescan();
}


void
AppsPanel::_Rescan()
{
	fSerial++;
	fList->MakeEmpty();
	BString title("Applications");
	if (fRoot.Length() > 0)
		title << " on " << fVolume;
	fTitle->SetText(title.String());
	_Status(fRoot.Length() > 0 ? "Reading the packages" B_UTF8_ELLIPSIS : "");
	_UpdateButtons();
	if (fRoot.Length() == 0)
		return;
	ScanRequest* request = new ScanRequest;
	request->target = BMessenger(this);
	request->root = fRoot;
	request->serial = fSerial;
	Start(ScanThread, request, "scan packages");
}


void
AppsPanel::_Status(const char* text)
{
	fStatus->SetText(text);
}


void
AppsPanel::_UpdateButtons()
{
	bool picked = fList->CurrentSelection() >= 0;
	fUninstall->SetEnabled(!fBusy && picked && fRoot == kBootRoot);
	fCleanup->SetEnabled(!fBusy && fRoot.Length() > 0);
}


void
AppsPanel::_Scanned(BMessage* message)
{
	std::vector<InstalledPackage>* packages = NULL;
	message->FindPointer("packages", reinterpret_cast<void**>(&packages));
	if (packages == NULL)
		return;
	// a scan of a volume that is not the one picked any more is of no use
	if (message->GetInt32("serial", -1) != fSerial) {
		delete packages;
		return;
	}
	off_t total = 0;
	for (size_t i = 0; i < packages->size(); i++) {
		fList->AddItem(new AppItem((*packages)[i]));
		total += (*packages)[i].size;
	}
	BString status;
	if (packages->empty())
		status = "No packages on this volume";
	else {
		status << static_cast<int32>(packages->size()) << " packages, "
			<< FormatBytes(static_cast<double>(total));
	}
	_Status(status.String());
	delete packages;
	_UpdateButtons();
}


void
AppsPanel::_Planned(BMessage* message)
{
	BString name, plan, output;
	message->FindString("package", &name);
	message->FindString("plan", &plan);
	message->FindString("output", &output);
	fBusy = false;
	_UpdateButtons();
	_Status("");

	if (plan.Length() == 0) {
		BString text("Haiku cannot uninstall ");
		text << name;
		if (output.Length() > 0)
			text << ":\n\n" << output;
		(new BAlert("uninstall", text.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
			B_STOP_ALERT))->Go(NULL);
		return;
	}
	// Haiku itself is a package: taking it away leaves a system that does not start
	if (plan.FindFirst("uninstall package haiku-") >= 0
		|| plan.FindFirst("uninstall package haiku_loader-") >= 0) {
		BString text("Uninstalling ");
		text << name << " would remove Haiku itself, so it is not done.\n\n" << plan;
		(new BAlert("uninstall", text.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
			B_STOP_ALERT))->Go(NULL);
		return;
	}
	BString text("Uninstall ");
	text << name << "?\n\n" << plan << "\n\nPackages that need it may stop working.";
	BAlert* alert = new BAlert("uninstall", text.String(), "Cancel", "Uninstall", NULL,
		B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	BMessage* answer = new BMessage(kMsgUninstallConfirmed);
	answer->AddString("package", name);
	alert->Go(new BInvoker(answer, BMessenger(this)));
}


// The alert of what can be cleaned up: a button for each thing that there is.
void
AppsPanel::_CleanupPlanned(BMessage* message)
{
	CleanupPlan* plan = NULL;
	message->FindPointer("plan", reinterpret_cast<void**>(&plan));
	if (plan == NULL)
		return;
	fPlan = *plan;
	delete plan;
	fBusy = false;
	_UpdateButtons();
	_Status("");

	BString text;
	const char* labels[2] = {NULL, NULL};
	BString states, trash;
	int32 actions = 0;
	if (!fPlan.oldStates.empty()) {
		text << "Old package states: " << static_cast<int32>(fPlan.oldStates.size()) << ", "
			<< FormatBytes(static_cast<double>(fPlan.oldStateBytes)) << ". Haiku keeps the "
			"files of every package that was removed or replaced, to be able to start an "
			"older state of the system. The newest " << kStatesKept << " states stay.\n\n";
		states << "Remove old states (" << FormatBytes(static_cast<double>(fPlan.oldStateBytes))
			<< ")";
		labels[actions++] = states.String();
	}
	if (!fPlan.trashItems.empty()) {
		text << "Trash: " << static_cast<int32>(fPlan.trashItems.size()) << " items, "
			<< FormatBytes(static_cast<double>(fPlan.trashBytes)) << ".\n\n";
		trash << "Empty the Trash (" << FormatBytes(static_cast<double>(fPlan.trashBytes)) << ")";
		labels[actions++] = trash.String();
	}
	if (actions == 0) {
		(new BAlert("cleanup", "There is nothing to clean up on this volume.", "OK", NULL,
			NULL, B_WIDTH_AS_USUAL, B_INFO_ALERT))->Go(NULL);
		return;
	}
	text << "What do you want to remove?";
	BAlert* alert = new BAlert("cleanup", text.String(), "Cancel", labels[0], labels[1],
		B_WIDTH_AS_USUAL, B_WARNING_ALERT);
	alert->SetShortcut(0, B_ESCAPE);
	BMessage* answer = new BMessage(kMsgCleanupChosen);
	// what the buttons after Cancel do, in order
	if (!fPlan.oldStates.empty())
		answer->AddString("action", "states");
	if (!fPlan.trashItems.empty())
		answer->AddString("action", "trash");
	alert->Go(new BInvoker(answer, BMessenger(this)));
}


void
AppsPanel::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgAppsScanned:
			_Scanned(message);
			break;
		case kMsgAppPicked:
			_UpdateButtons();
			break;
		case kMsgUninstallApp:
		{
			AppItem* item = static_cast<AppItem*>(fList->ItemAt(fList->CurrentSelection()));
			if (fBusy || item == NULL || !PlainName(item->Package().name.String()))
				break;
			fBusy = true;
			_UpdateButtons();
			BString text("Checking what removing ");
			text << item->Package().name << " takes with it" B_UTF8_ELLIPSIS;
			_Status(text.String());
			PlanRequest* request = new PlanRequest;
			request->target = BMessenger(this);
			request->name = item->Package().name;
			Start(PlanThread, request, "uninstall plan");
			break;
		}
		case kMsgUninstallPlanned:
			_Planned(message);
			break;
		case kMsgUninstallConfirmed:
		{
			int32 button;
			BString name;
			if (message->FindInt32("which", &button) != B_OK || button != 1
				|| message->FindString("package", &name) != B_OK || !PlainName(name.String())
				|| fBusy) {
				break;
			}
			fBusy = true;
			_UpdateButtons();
			BString text("Uninstalling ");
			text << name << B_UTF8_ELLIPSIS;
			_Status(text.String());
			PlanRequest* request = new PlanRequest;
			request->target = BMessenger(this);
			request->name = name;
			Start(UninstallThread, request, "uninstall");
			break;
		}
		case kMsgUninstallDone:
		{
			BString name, output;
			message->FindString("package", &name);
			message->FindString("output", &output);
			fBusy = false;
			if (!message->GetBool("ok", false)) {
				BString text(name);
				text << " was not uninstalled";
				if (output.Length() > 0)
					text << ": " << output;
				(new BAlert("uninstall", text.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
					B_STOP_ALERT))->Go(NULL);
			}
			_Rescan();
			break;
		}
		case kMsgCleanup:
		{
			if (fBusy)
				break;
			fBusy = true;
			_UpdateButtons();
			_Status("Looking for what can be removed" B_UTF8_ELLIPSIS);
			CleanupRequest* request = new CleanupRequest;
			request->target = BMessenger(this);
			request->root = fRoot;
			request->plan = true;
			Start(CleanupThread, request, "cleanup plan");
			break;
		}
		case kMsgCleanupPlanned:
			_CleanupPlanned(message);
			break;
		case kMsgCleanupChosen:
		{
			int32 button;
			if (message->FindInt32("which", &button) != B_OK || button < 1 || fBusy)
				break;
			BString action;
			if (message->FindString("action", button - 1, &action) != B_OK)
				break;
			CleanupRequest* request = new CleanupRequest;
			request->target = BMessenger(this);
			request->root = fRoot;
			request->plan = false;
			request->paths = action == "states" ? fPlan.oldStates : fPlan.trashItems;
			fBusy = true;
			_UpdateButtons();
			_Status("Removing" B_UTF8_ELLIPSIS);
			Start(CleanupThread, request, "cleanup");
			break;
		}
		case kMsgCleanupDone:
		{
			fBusy = false;
			BString text("Freed ");
			text << FormatBytes(static_cast<double>(message->GetInt64("freed", 0)));
			_Rescan();
			_Status(text.String());
			break;
		}
		default:
			BView::MessageReceived(message);
			break;
	}
}
