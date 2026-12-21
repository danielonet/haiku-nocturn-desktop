/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockApp.h"

#include <string.h>

#include <Application.h>
#include <DecoratorPrivate.h>
#include <Deskbar.h>
#include <InterfacePrivate.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <SupportDefs.h>

#include "DockDefs.h"
#include "DockWindow.h"
#include "DockWindows.h"
#include "NocturnePaths.h"
#include "NocturneSystemIcons.h"
#include "TopBarWindow.h"


using namespace Nocturne;


DockApp::DockApp()
	:
	BApplication(kSignature),
	fGuard(NULL),
	fDockWindow(NULL),
	fGuardTicks(0),
	fLookMissing(false)
{
}


DockApp::~DockApp()
{
	delete fGuard;
}


void
DockApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	Nocturne::ApplySystemIcons();
	// the top bar is window 0: that is the frame the Deskbar protocol reports
	(new TopBarWindow())->Show();
	DockWindow* dock = new DockWindow();
	fDockWindow = dock;
	dock->Show();
	fGuard =
		new BMessageRunner(BMessenger(this), new BMessage(kMsgGuardWindows), kGuardInterval);
}


void
DockApp::RefsReceived(BMessage* message)
{
	// BApplication handles B_REFS_RECEIVED itself, so the dock view
	// gets the references from here
	if (fDockWindow != NULL)
		fDockWindow->PostMessage(message, fDockWindow->ChildAt(0));
}


void
DockApp::MessageReceived(BMessage* message)
{
	BMessage reply(B_REPLY);
	switch (message->what) {
	case kMsgGuardWindows:
		KeepWindowsClearOfBars(Team());
		fGuardTicks++;
		if (fGuardTicks % kLookCheckInterval == 0)
			_KeepLook();
		if (fGuardTicks % kTrashCheckInterval == 0)
			Nocturne::UpdateTrashIcon();
		return;
	case kMsgLocation:
		reply.AddInt32("location", B_DESKBAR_TOP);
		reply.AddBool("expanded", false);
		break;
	case kMsgIsExpanded:
		reply.AddBool("expanded", false);
		break;
	case kMsgIsAlwaysOnTop:
		reply.AddBool("always on top", true);
		break;
	case kMsgIsAutoRaise:
		reply.AddBool("auto raise", false);
		break;
	case kMsgIsAutoHide:
		reply.AddBool("auto hide", false);
		break;
	default:
		BApplication::MessageReceived(message);
		return;
	}
	message->SendReply(&reply);
}


void
DockApp::_KeepLook()
{
	Nocturne::Settings appearance("appearance");
	appearance.Load();
	if (appearance.Get("look", "nocturne") == "stock") {
		fLookMissing = false;
		return;
	}

	BPath decorator;
	BPath controlLook;
	FindNocturneFile("add-ons/decorators/Nocturne", decorator);
	FindNocturneFile("add-ons/control_look/NocturneControlLook", controlLook);

	BString currentDecorator;
	BString currentControlLook;
	BPrivate::get_decorator(currentDecorator);
	BPrivate::get_control_look(currentControlLook);
	bool decoratorMissing = currentDecorator != decorator.Path();
	bool controlLookMissing = currentControlLook != controlLook.Path();

	if (!decoratorMissing && !controlLookMissing) {
		fLookMissing = false;
		return;
	}
	if (!fLookMissing) {
		fLookMissing = true;
		return;
	}
	Nocturne::Log::Info("the window look was lost (decorator '%s', control look '%s'), "
		"setting it again", currentDecorator.String(), currentControlLook.String());
	if (decoratorMissing) {
		status_t status = BPrivate::set_decorator(BString(decorator.Path()));
		if (status != B_OK)
			Nocturne::Log::Error("cannot set the decorator: %s", strerror(status));
	}
	if (controlLookMissing) {
		status_t status = BPrivate::set_control_look(BString(controlLook.Path()));
		if (status != B_OK)
			Nocturne::Log::Error("cannot set the control look: %s", strerror(status));
	}
	fLookMissing = false;
}
