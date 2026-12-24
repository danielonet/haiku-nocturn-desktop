/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NAME_DIALOG_H
#define NAME_DIALOG_H


#include <Messenger.h>
#include <TextControl.h>
#include <Window.h>

#include "NocturneLog.h"


// A small window that asks for a name (to rename an item, or to name a new folder). The answer
// goes to the window that asked as a copy of "reply" with the name added as "name".
class NameDialog : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "NameDialog")
								NameDialog(BWindow* owner, const char* title, const char* initial,
									BMessage* reply);
	virtual						~NameDialog();

	virtual	void				MessageReceived(BMessage* message);

private:
			BMessenger			fOwner;
			BMessage*			fReply;
			BTextControl*		fName;
};


#endif	// NAME_DIALOG_H
