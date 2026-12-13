/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne keys: an input_server filter that opens Vitals when Ctrl+Alt+Del is pressed.
// Haiku's keyboard device shows the Team Monitor itself, before any filter sees the keys, and
// that cannot be switched off. The Team Monitor stays as the way out of a hung desktop; the
// filter lets every key through and only adds the launch of Vitals.

#include <Entry.h>
#include <InterfaceDefs.h>
#include <InputServerFilter.h>
#include <Message.h>
#include <OS.h>
#include <Roster.h>

#include "NocturnePaths.h"


static const char* kVitalsSignature = "application/x-vnd.Nocturne-Vitals";
static const int32 kDeleteKey = 0x34;


class NocturneKeysFilter : public BInputServerFilter {
public:
	virtual filter_result
	Filter(BMessage* message, BList* outList)
	{
		if (message->what != B_KEY_DOWN)
			return B_DISPATCH_MESSAGE;

		int32 key = 0;
		int32 modifiers = 0;
		int32 repeat = 0;
		if (message->FindInt32("key", &key) != B_OK || key != kDeleteKey
			|| message->FindInt32("modifiers", &modifiers) != B_OK
			|| message->FindInt32("be:key_repeat", &repeat) == B_OK) {
			return B_DISPATCH_MESSAGE;
		}
		if ((modifiers & B_CONTROL_KEY) == 0 || (modifiers & B_COMMAND_KEY) == 0)
			return B_DISPATCH_MESSAGE;

		// Launching waits for the registrar, so it must not block the keyboard
		thread_id thread = spawn_thread(_Launch, "launch vitals", B_NORMAL_PRIORITY, NULL);
		if (thread >= 0)
			resume_thread(thread);
		return B_DISPATCH_MESSAGE;
	}

private:
	static status_t
	_Launch(void*)
	{
		BPath path;
		Nocturne::FindNocturneFile("apps/Nocturne/Vitals", path);
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) == B_OK && be_roster->Launch(&ref) == B_OK)
			return B_OK;
		return be_roster->Launch(kVitalsSignature);
	}
};


extern "C" BInputServerFilter*
instantiate_input_filter()
{
	return new NocturneKeysFilter();
}
