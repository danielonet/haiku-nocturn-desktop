/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WatchdogApp.h"

#include <stdlib.h>

#include <Entry.h>
#include <Message.h>
#include <Messenger.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>

#include "NocturnePaths.h"
#include "NocturneSettings.h"


static const char* const kSignature = "application/x-vnd.Nocturne-Watchdog";
static const uint32 kMsgCheck = 'wdCh';
static const bigtime_t kInterval = 3000000;
static const bigtime_t kAnswerTimeout = 2000000;
static const bigtime_t kQuitTimeout = 3000000;

// Right after the login the programs are still being started by Nocturne Start and by the launch
// daemon: nothing is judged before this has passed.
static const bigtime_t kLoginGrace = 40000000;


// What a start job needs. The job runs in a thread of its own: Launch() does not return before
// the program has registered, and the check must not wait for it.
struct StartJob {
	WatchEntry	entry;
	WatchAction	action;
	team_id		team;
	bool		heldByOther;
	int32*		jobs;
};


// The name for launch_roster: the signature without "application/".
static BString
DaemonName(const BString& signature)
{
	BString name(signature);
	name.RemoveFirst("application/");
	return name;
}


// Stops a program kindly, and by force when it does not quit.
static void
StopTeam(team_id team)
{
	if (team < 0)
		return;
	BMessenger(NULL, team).SendMessage(B_QUIT_REQUESTED);
	bigtime_t until = system_time() + kQuitTimeout;
	team_info info;
	while (system_time() < until && get_team_info(team, &info) == B_OK)
		snooze(100000);
	if (get_team_info(team, &info) == B_OK)
		kill_team(team);
}


static int32
RunStartJob(void* data)
{
	StartJob* job = static_cast<StartJob*>(data);
	const WatchEntry& entry = job->entry;

	if (job->action == kWatchRestart)
		StopTeam(job->team);

	// The dock runs under the signature of the Deskbar, which the launch daemon keeps: it
	// has to be stopped for the signature to be free, even when the daemon has not started the
	// Deskbar yet. A plain quit would make it start again.
	bool isDock = entry.sharesSignature && entry.name.StartsWith("Nocturne");
	if (isDock) {
		BString command("launch_roster stop ");
		command << DaemonName(entry.signature);
		system(command.String());
		snooze(2000000);
		// a Deskbar that the daemon did not start (the fallback of nocturne_start) is still
		// there and holds the signature
		BString quit("hey ");
		quit << entry.signature << " quit";
		system(quit.String());
		snooze(1000000);
	}

	if (entry.path.ByteAt(0) == '/' && !entry.name.StartsWith("Nocturne")) {
		// Tracker and the Deskbar belong to the launch daemon
		BString command("launch_roster start ");
		command << DaemonName(entry.signature);
		system(command.String());
	} else {
		BPath path;
		BString relative("apps/Nocturne/");
		relative << entry.path;
		Nocturne::FindNocturneFile(relative.String(), path);
		entry_ref ref;
		status_t status = get_ref_for_path(path.Path(), &ref);
		if (status == B_OK && isDock) {
			// launching the dock through the roster did not bring it back on the Haiku VM, so
			// it is started as nocturne_start does it
			BString command;
			command << "\"" << path.Path() << "\" &";
			system(command.String());
		} else if (status == B_OK) {
			// the launcher lives hidden until it is called
			const char* hidden[1] = {"--hidden"};
			bool isLauncher = entry.name == "NocturneLauncher";
			status = be_roster->Launch(&ref, isLauncher ? 1 : 0, isLauncher ? hidden : NULL);
		}
		if (status != B_OK && status != B_ALREADY_RUNNING) {
			Nocturne::Log::Error("could not start %s: %s", entry.name.String(),
				strerror(status));
		}
	}

	atomic_add(job->jobs, -1);
	delete job;
	return 0;
}


WatchdogApp::WatchdogApp()
	:
	BApplication(kSignature),
	fRunner(NULL),
	fJobs(0)
{
}


WatchdogApp::~WatchdogApp()
{
	delete fRunner;
}


void
WatchdogApp::ReadyToRun()
{
	Nocturne::Log::Info("ready");
	BMessage check(kMsgCheck);
	fRunner = new BMessageRunner(this, &check, kInterval);
}


void
WatchdogApp::MessageReceived(BMessage* message)
{
	if (message->what == kMsgCheck)
		_Check();
	else
		BApplication::MessageReceived(message);
}


void
WatchdogApp::_Check()
{
	bigtime_t now = system_time();
	if (now < kLoginGrace || atomic_get(&fJobs) > 0)
		return;

	// the settings are read every time, so a switch of the layout or the look is followed
	Nocturne::Settings layout("layout");
	layout.Load();
	Nocturne::Settings appearance("appearance");
	appearance.Load();
	fLayout = layout.Get("mode", "dock");
	std::vector<WatchEntry> programs
		= WatchedPrograms(fLayout.String(), appearance.Get("look", "nocturne").String());

	for (size_t i = 0; i < programs.size(); i++) {
		const WatchEntry& entry = programs[i];
		std::map<BString, WatchItem>::iterator found = fItems.find(entry.name);
		if (found == fItems.end()) {
			found = fItems.insert(std::make_pair(entry.name,
				WatchItem(entry.name.String(), entry.minimumWindows))).first;
		}

		team_id team = -1;
		bool heldByOther = false;
		WatchSample sample = _Look(entry, team, heldByOther);
		WatchAction action = found->second.Check(sample, now);
		if (action != kWatchNothing) {
			// what was seen, so a restart that does not help can be understood from the log
			Nocturne::Log::Info("%s: running %d, answers %d, windows %d", entry.name.String(),
				sample.running ? 1 : 0, sample.responding ? 1 : 0,
				static_cast<int>(sample.windows));
			_Act(entry, action, team, heldByOther);
		}
	}
}


WatchSample
WatchdogApp::_Look(const WatchEntry& entry, team_id& team, bool& heldByOther)
{
	WatchSample sample;
	sample.running = false;
	sample.responding = false;
	sample.windows = 0;

	app_info info;
	if (be_roster->GetAppInfo(entry.signature.String(), &info) != B_OK)
		return sample;
	if (!IsRightProgram(entry, info.ref.name)) {
		// another program has the signature: the right one is not running
		heldByOther = true;
		return sample;
	}

	sample.running = true;
	team = info.team;

	// a program that is stopped in the debugger after a crash is running, but does not answer
	BMessage count(B_COUNT_PROPERTIES);
	count.AddSpecifier("Window");
	BMessage reply;
	int32 windows = 0;
	if (BMessenger(NULL, team).SendMessage(&count, &reply, kAnswerTimeout, kAnswerTimeout)
			== B_OK
		&& reply.FindInt32("result", &windows) == B_OK) {
		sample.responding = true;
		sample.windows = windows;
	}
	return sample;
}


void
WatchdogApp::_Act(const WatchEntry& entry, WatchAction action, team_id team, bool heldByOther)
{
	if (action == kWatchGiveUp) {
		Nocturne::Log::Error("%s keeps failing: left alone for ten minutes", entry.name.String());
		// never leave the desktop without a bar
		if (entry.name == "NocturneDock")
			system("launch_roster start x-vnd.Be-TSKB");
		return;
	}

	Nocturne::Log::Info("%s %s (held by another program: %s)", entry.name.String(),
		action == kWatchStart ? "is not running: started again" : "does not answer or is "
			"incomplete: stopped and started again",
		heldByOther ? "yes" : "no");
	StartJob* job = new StartJob;
	job->entry = entry;
	job->action = action;
	job->team = team;
	job->heldByOther = heldByOther;
	job->jobs = &fJobs;
	atomic_add(&fJobs, 1);
	thread_id thread = spawn_thread(RunStartJob, "watchdog start", B_NORMAL_PRIORITY, job);
	if (thread < 0) {
		atomic_add(&fJobs, -1);
		delete job;
		Nocturne::Log::Error("could not start a thread for %s", entry.name.String());
		return;
	}
	resume_thread(thread);
}
