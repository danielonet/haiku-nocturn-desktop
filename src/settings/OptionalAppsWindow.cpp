/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "OptionalAppsWindow.h"

#include <LayoutBuilder.h>
#include <String.h>
#include <StringView.h>

#include "NocturneScreenFit.h"
#include "SettingsDefs.h"


OptionalAppsWindow::OptionalAppsWindow(BMessenger target)
	:
	BWindow(BRect(0, 0, 10, 10), "Optional apps", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target)
{
	BLayoutBuilder::Group<> layout(this, B_VERTICAL, B_USE_DEFAULT_SPACING);
	layout.SetInsets(B_USE_WINDOW_SPACING)
		.Add(new BStringView(NULL, "Choose the apps to install."));

	for (int32 i = 0; i < kOptionalAppCount; i++) {
		bool installed = OptionalAppInstalled(kOptionalApps[i].key);
		BString label(kOptionalApps[i].name);
		if (installed)
			label << " (installed)";
		fChecks[i] = new BCheckBox(kOptionalApps[i].key, label.String(),
			new BMessage(kMsgOptionalChecked));
		fChecks[i]->SetEnabled(!installed);
		BStringView* note = new BStringView(NULL, kOptionalApps[i].note);
		note->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
		layout.AddGroup(B_VERTICAL, 0)
			.Add(fChecks[i])
			.AddGroup(B_HORIZONTAL, 0)
				.AddStrut(20)
				.Add(note)
				.AddGlue()
			.End()
		.End();
	}

	BButton* cancel = new BButton("Cancel", new BMessage(B_QUIT_REQUESTED));
	fInstall = new BButton("Install", new BMessage(kMsgOptionalInstall));
	fInstall->MakeDefault(true);
	layout.AddGroup(B_HORIZONTAL)
		.AddGlue()
		.Add(cancel)
		.Add(fInstall)
	.End();
	_UpdateInstallButton();
	CenterOnScreen();

	Nocturne::FitWindowToScreen(this);
}


void
OptionalAppsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgOptionalChecked:
			_UpdateInstallButton();
			break;
		case kMsgOptionalInstall:
		{
			BMessage install(kMsgInstallOptional);
			for (int32 i = 0; i < kOptionalAppCount; i++) {
				if (fChecks[i]->IsEnabled() && fChecks[i]->Value() == B_CONTROL_ON)
					install.AddString("app", kOptionalApps[i].key);
			}
			fTarget.SendMessage(&install);
			PostMessage(B_QUIT_REQUESTED);
			break;
		}
		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
OptionalAppsWindow::_UpdateInstallButton()
{
	bool any = false;
	for (int32 i = 0; i < kOptionalAppCount; i++) {
		if (fChecks[i]->IsEnabled() && fChecks[i]->Value() == B_CONTROL_ON)
			any = true;
	}
	fInstall->SetEnabled(any);
}
