/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InstallJob.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>

#include <Message.h>
#include <SupportDefs.h>

#include "InstallOutput.h"
#include "SettingsDefs.h"


int32
InstallPackages(void* data)
{
	InstallJob* job = static_cast<InstallJob*>(data);

	BString command;
	if (job->command.Length() > 0)
		command = job->command;
	else
		command << "pkgman install -y " << job->packages << " 2>&1";
	FILE* output = popen(command.String(), "r");
	if (output == NULL) {
		BMessage done(kMsgInstallDone);
		done.AddInt32("status", -1);
		done.AddString("text", "Could not start pkgman.");
		job->target.SendMessage(&done);
		delete job;
		return 0;
	}

	BString line, lastText;
	int32 escape = 0;
	for (;;) {
		int character = fgetc(output);
		bool finished = FeedInstallOutput(character, escape, line);
		if (finished && line.Trim().Length() > 0) {
			line.Trim();
			BMessage progress(kMsgInstallProgress);
			progress.AddString("text", line.String());
			float percent;
			if (ProgressPercent(line, &percent))
				progress.AddFloat("percent", percent);
			job->target.SendMessage(&progress);
			lastText = line;
			line = "";
		}
		if (character == EOF)
			break;
	}

	int result = pclose(output);
	BMessage done(kMsgInstallDone);
	done.AddInt32("status", WIFEXITED(result) ? WEXITSTATUS(result) : -1);
	done.AddString("text", lastText.String());
	job->target.SendMessage(&done);
	delete job;
	return 0;
}
