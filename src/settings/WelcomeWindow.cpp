/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WelcomeWindow.h"

#include <Bitmap.h>
#include <Button.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <Messenger.h>
#include <Path.h>
#include <String.h>
#include <StringView.h>
#include <TranslationUtils.h>
#include <Window.h>

#include "NocturnePaths.h"
#include "NocturneScreenFit.h"
#include "NocturneSettings.h"
#include "NocturneSystem.h"
#include "SettingsDefs.h"
#include "SplashView.h"

using namespace Nocturne;


WelcomeWindow::WelcomeWindow(BMessenger target)
	:
	BWindow(BRect(0, 0, 10, 10), "Welcome to Nocturne", B_TITLED_WINDOW,
		B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_AUTO_UPDATE_SIZE_LIMITS),
	fTarget(target)
{
	BPath path;
	BBitmap* picture = NULL;
	if (FindNocturneFile("data/artwork/nocturne/splash.png", path))
		picture = BTranslationUtils::GetBitmap(path.Path());

	BButton* later = new BButton("Not now", new BMessage(B_QUIT_REQUESTED));
	BButton* turnOn = new BButton("Turn on Nocturne", new BMessage(kMsgTurnOn));
	turnOn->MakeDefault(true);

	BString goBack;
	goBack << "You can go back to stock " << RunningSystemName() << " any time: Settings > Reset.";

	BLayoutBuilder::Group<>(this, B_VERTICAL, 0)
		.Add(new SplashView(picture))
		.AddGroup(B_VERTICAL, B_USE_DEFAULT_SPACING)
			.SetInsets(B_USE_WINDOW_SPACING)
			.Add(new BStringView(NULL,
				"Nocturne is installed. Turn it on to switch this desktop to the Nocturne look."))
			.Add(new BStringView(NULL, goBack.String()))
			.AddGroup(B_HORIZONTAL)
				.AddGlue()
				.Add(later)
				.Add(turnOn)
			.End()
		.End();
	CenterOnScreen();

	Nocturne::FitWindowToScreen(this);
}


void
WelcomeWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgTurnOn) {
		fTarget.SendMessage(kMsgTurnOn);
		PostMessage(B_QUIT_REQUESTED);
		return;
	}
	BWindow::MessageReceived(message);
}
