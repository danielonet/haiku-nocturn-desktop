/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InstallDetailsWindow.h"
#include "NocturneScreenFit.h"

#include <LayoutBuilder.h>
#include <ScrollView.h>


InstallDetailsWindow::InstallDetailsWindow(BRect parentFrame, bool withFiles)
	:
	BWindow(BRect(parentFrame.left + 40, parentFrame.top + 60, parentFrame.left + 659,
			parentFrame.top + 599),
		"Details", B_TITLED_WINDOW, B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fRemoving(false),
	fFileCount(0)
{
	SetSizeLimits(420, 2000, 360, 2000);

	fPhase = new BStringView("phase", "");
	fBar = new BStatusBar("bar");
	fBar->SetMaxValue(100);
	fBar->SetBarHeight(10);

	fOutput = new BTextView("output");
	fOutput->MakeEditable(false);
	fOutput->SetWordWrap(false);
	fOutput->SetFont(be_fixed_font);
	BScrollView* outputScroll = new BScrollView("outputScroll", fOutput, 0, true, true);

	fFilesTitle = new BStringView("filesTitle", "Files");
	fFiles = new BListView("files");
	fFilesScroll = new BScrollView("filesScroll", fFiles, 0, false, true);

	BStringView* outputTitle = new BStringView("outputTitle", "What pkgman says");
	BFont bold(be_bold_font);
	outputTitle->SetFont(&bold);
	fFilesTitle->SetFont(&bold);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_SPACING)
		.Add(fPhase)
		.Add(fBar)
		.Add(outputTitle)
		.Add(outputScroll, 3.0f)
		.Add(fFilesTitle)
		.Add(fFilesScroll, 2.0f);

	// a job that gives no list of files, such as several packages at once, has no room for it
	if (!withFiles) {
		fFilesTitle->Hide();
		fFilesScroll->Hide();
	}

	Nocturne::FitWindowToScreen(this);
}


void
InstallDetailsWindow::MessageReceived(BMessage* message)
{
	if (message->what == kMsgDetailsState)
		_Apply(message);
	else
		BWindow::MessageReceived(message);
}


void
InstallDetailsWindow::AddState(BMessage* message, const InstallProgress& progress)
{
	BString title;
	if (progress.Failed()) {
		title << progress.Package()
			<< (progress.Removing() ? " was not removed" : " was not installed");
	}
	else if (progress.Phase() == kPhaseDone)
		title << (progress.Removing() ? "Removed " : "Installed ") << progress.Package();
	else
		title << (progress.Removing() ? "Removing " : "Installing ") << progress.Package();
	message->AddString("title", title);
	message->AddBool("removing", progress.Removing());
	message->AddString("phase", progress.PhaseText());
	message->AddFloat("fraction", progress.Fraction());
	message->AddBool("failed", progress.Failed());
}


void
InstallDetailsWindow::_Apply(BMessage* message)
{
	BString title;
	if (message->FindString("title", &title) == B_OK) {
		SetTitle(title.String());
		fPackage = title;
	}
	fRemoving = message->GetBool("removing", fRemoving);
	BString phase;
	if (message->FindString("phase", &phase) == B_OK)
		fPhase->SetText(phase.String());
	float fraction;
	if (message->FindFloat("fraction", &fraction) == B_OK)
		fBar->SetTo(fraction * 100);

	if (message->GetBool("reset", false)) {
		fOutput->SetText("");
		fFiles->MakeEmpty();
		fFileCount = 0;
	}

	BString line;
	bool added = false;
	for (int32 i = 0; message->FindString("line", i, &line) == B_OK; i++) {
		line << '\n';
		fOutput->Insert(fOutput->TextLength(), line.String(), line.Length());
		added = true;
	}
	if (added)
		fOutput->ScrollToOffset(fOutput->TextLength());

	BString file;
	for (int32 i = 0; message->FindString("file", i, &file) == B_OK; i++) {
		fFiles->AddItem(new BStringItem(file.String()));
		fFileCount++;
	}
	BString filesTitle(fRemoving ? "Files the package had" : "Files in the package");
	if (fFileCount > 0)
		filesTitle << " (" << fFileCount << ")";
	fFilesTitle->SetText(filesTitle.String());
}
