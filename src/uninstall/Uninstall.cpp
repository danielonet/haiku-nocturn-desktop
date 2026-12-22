/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// The "Uninstall Nocturne" icon on the desktop: asks once, then runs nocturne_uninstall in a
// Terminal, where its progress can be read.


#include <stdlib.h>

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <Path.h>
#include <String.h>

#include "NocturneLog.h"
#include "NocturnePaths.h"
#include "NocturneSystem.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Uninstall";


class UninstallApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "UninstallApp")

	UninstallApp()
		:
		BApplication(kSignature)
	{
	}

	virtual void
	ReadyToRun()
	{
		BString question;
		question << "Remove Nocturne completely?\n\n" << Nocturne::RunningSystemName()
			<< " goes back to its stock look, and everything Nocturne installed is deleted, "
			"including its settings and the package.";
		BAlert* alert = new BAlert("Uninstall", question.String(), "Cancel", "Remove Nocturne",
			NULL, B_WIDTH_AS_USUAL, B_WARNING_ALERT);
		alert->SetShortcut(0, B_ESCAPE);
		// Return must not remove everything
		alert->ButtonAt(0)->MakeDefault(true);
		if (alert->Go() == 1)
			_Remove();
		PostMessage(B_QUIT_REQUESTED);
	}

private:
	void
	_Remove()
	{
		BPath script;
		if (!Nocturne::FindNocturneFile("bin/nocturne_uninstall", script)) {
			Nocturne::Log::Error("uninstall: nocturne_uninstall is not installed");
			return;
		}
		BString command("Terminal -t 'Remove Nocturne' sh -c \"'");
		command << script.Path() << "'; echo; echo 'Press Return to close this window.'; "
			"read answer\" >/dev/null 2>&1 &";
		if (system(command.String()) != 0)
			Nocturne::Log::Error("uninstall: cannot open a Terminal");
	}
};


int
main()
{
	Nocturne::Log::Start("NocturneUninstall");
	try {
		UninstallApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
	}
	Nocturne::Log::Stop();
	return 0;
}
