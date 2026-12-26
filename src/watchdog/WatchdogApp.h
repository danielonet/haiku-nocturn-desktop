/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WATCHDOG_APP_H
#define WATCHDOG_APP_H


#include <map>
#include <vector>

#include <Application.h>
#include <MessageRunner.h>
#include <String.h>

#include "NocturneLog.h"
#include "WatchPolicy.h"


// Looks at the programs of the desktop every few seconds and starts again the ones that are gone,
// hung or missing a window. The rules are in WatchPolicy.
class WatchdogApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "WatchdogApp")
								WatchdogApp();
	virtual						~WatchdogApp();

	virtual	void				ReadyToRun();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Check();
			WatchSample			_Look(const WatchEntry& entry, team_id& team,
									bool& heldByOther);
			void				_Act(const WatchEntry& entry, WatchAction action, team_id team,
									bool heldByOther);

			BMessageRunner*		fRunner;
			std::map<BString, WatchItem> fItems;
			// the number of start jobs running, which are threads of their own
			int32				fJobs;
			BString				fLayout;
};


#endif	// WATCHDOG_APP_H
