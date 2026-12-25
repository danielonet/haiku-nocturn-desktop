/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InstallProgress.h"

#include <algorithm>

#include "InstallOutput.h"


// The log keeps this many lines; the oldest go first.
static const size_t kMaxLines = 4000;


InstallProgress::InstallProgress()
	:
	fRemoving(false),
	fPhase(kPhaseStarting),
	fDownload(0),
	fDownloaded(0),
	fFailed(false),
	fLastWasDownload(false)
{
}


void
InstallProgress::Start(const char* package, bool remove)
{
	fPackage = package;
	fRemoving = remove;
	fPhase = kPhaseStarting;
	fDownload = 0;
	fDownloaded = 0;
	fDownloadFile = "";
	fCompleted = "";
	fFailed = false;
	fLastWasDownload = false;
	fLines.clear();
	fChanges.clear();
}


void
InstallProgress::Feed(const BString& text)
{
	BString line(text);
	line.Trim();
	if (line.Length() == 0)
		return;

	bool download = false;
	float percent;
	if (line.FindFirst(".hpkg") >= 0 && ProgressPercent(line, &percent)) {
		// "  45% tree-2.2.1-1-x86_64.hpkg [44.71 KiB]"
		download = true;
		fPhase = kPhaseDownloading;
		fDownload = percent;
		int32 start = line.FindFirst('%') + 1;
		int32 end = line.FindFirst(".hpkg") + 5;
		BString file;
		line.CopyInto(file, start, end - start);
		file.Trim();
		fDownloadFile = file;
		// each package that is needed is downloaded on its own, up to 100%
		if (percent >= 100 && file != fCompleted) {
			fCompleted = file;
			fDownloaded++;
		}
	} else if (line.FindFirst("The following changes will be made") >= 0) {
		fPhase = kPhasePlan;
	} else if (line.FindFirst("Applying changes") >= 0) {
		fPhase = kPhaseApplying;
	} else if (line.FindFirst("Cleaning up") >= 0) {
		fPhase = kPhaseCleaning;
	} else if (line.FindFirst("Validating checksum") >= 0 && fPhase < kPhaseDownloading) {
		fPhase = kPhaseChecking;
	} else if (line.FindFirst("install package ") == 0 || line.FindFirst("remove package ") == 0
		|| line.FindFirst("upgrade package ") == 0
		|| line.FindFirst("uninstall package ") == 0) {
		fChanges.push_back(line);
	}

	// the percentage of a download is redrawn many times: one line of the log for it
	if (download && fLastWasDownload && !fLines.empty())
		fLines.back() = line;
	else {
		fLines.push_back(line);
		if (fLines.size() > kMaxLines)
			fLines.erase(fLines.begin());
	}
	fLastWasDownload = download;
}


void
InstallProgress::Finish(bool success)
{
	fFailed = !success;
	if (success)
		fPhase = kPhaseDone;
}


InstallPhase
InstallProgress::Phase() const
{
	return fPhase;
}


BString
InstallProgress::PhaseText() const
{
	BString text;
	switch (fPhase) {
		case kPhaseStarting:
			text = "Starting";
			break;
		case kPhaseChecking:
			text = "Checking the package lists";
			break;
		case kPhasePlan:
			text = "Working out the changes";
			break;
		case kPhaseDownloading:
			text << "Downloading " << fDownloadFile << " " << static_cast<int32>(fDownload)
				<< "%";
			break;
		case kPhaseApplying:
			text = "Applying the changes";
			break;
		case kPhaseCleaning:
			text = "Cleaning up";
			break;
		case kPhaseDone:
			text = fRemoving ? "Removed" : "Installed";
			break;
	}
	if (fFailed)
		text.Prepend("Failed: ");
	return text;
}


float
InstallProgress::Fraction() const
{
	switch (fPhase) {
		case kPhaseStarting:
			return 0;
		case kPhaseChecking:
			return 0.05f;
		case kPhasePlan:
			return 0.10f;
		case kPhaseDownloading:
		{
			// the downloads of all the packages of the plan share the stretch
			float total = std::max<float>(1, static_cast<float>(fChanges.size()));
			float done = static_cast<float>(fDownloaded) + (fDownload < 100 ? fDownload / 100 : 0);
			return 0.10f + 0.70f * std::min(1.0f, done / total);
		}
		case kPhaseApplying:
			return 0.85f;
		case kPhaseCleaning:
			return 0.95f;
		case kPhaseDone:
			return 1;
	}
	return 0;
}


bool
InstallProgress::Failed() const
{
	return fFailed;
}


const BString&
InstallProgress::Package() const
{
	return fPackage;
}


bool
InstallProgress::Removing() const
{
	return fRemoving;
}


const std::vector<BString>&
InstallProgress::Lines() const
{
	return fLines;
}


const std::vector<BString>&
InstallProgress::Changes() const
{
	return fChanges;
}
