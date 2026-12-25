/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INSTALL_PROGRESS_H
#define INSTALL_PROGRESS_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>


enum InstallPhase {
	kPhaseStarting,
	kPhaseChecking,
	kPhasePlan,
	kPhaseDownloading,
	kPhaseApplying,
	kPhaseCleaning,
	kPhaseDone
};


// What pkgman has said so far about one install or removal: the lines it printed, the step it is
// at and how far along that makes the job. pkgman gives a real percentage only while it downloads
// a package; the other steps (checking the lists, applying the changes, cleaning up) have none, so
// the fraction jumps to a fixed point for each of them.
class InstallProgress {
public:
								InstallProgress();

			void				Start(const char* package, bool remove);
			// one finished line of the output, as FeedInstallOutput gives it
			void				Feed(const BString& line);
			// the job has ended; a failure keeps the step it stopped at
			void				Finish(bool success);

			InstallPhase		Phase() const;
			// what the step is, for a line of text: "Downloading tree-2.2.1-1-x86_64.hpkg 45%"
			BString				PhaseText() const;
			// 0 to 1
			float				Fraction() const;
			bool				Failed() const;
			const BString&		Package() const;
			bool				Removing() const;
			const std::vector<BString>&	Lines() const;
			// the packages pkgman said it would install, remove or upgrade, one line for each
			const std::vector<BString>&	Changes() const;

private:
			BString				fPackage;
			bool				fRemoving;
			InstallPhase		fPhase;
			float				fDownload;
			// the packages that have been downloaded whole
			int32				fDownloaded;
			BString				fDownloadFile;
			BString				fCompleted;
			bool				fFailed;
			bool				fLastWasDownload;
			std::vector<BString> fLines;
			std::vector<BString> fChanges;
};


#endif	// INSTALL_PROGRESS_H
