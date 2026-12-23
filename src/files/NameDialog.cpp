/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NameDialog.h"

#include <Button.h>
#include <LayoutBuilder.h>
#include <TextView.h>


static const uint32 kMsgOk = 'ndOk';


NameDialog::NameDialog(BWindow* owner, const char* title, const char* initial, BMessage* reply)
	:
	BWindow(BRect(0, 0, 360, 100), title, B_TITLED_WINDOW_LOOK, B_NORMAL_WINDOW_FEEL,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_CLOSE_ON_ESCAPE),
	fOwner(owner),
	fReply(reply)
{
	fName = new BTextControl("name", "Name:", initial, NULL);
	fName->SetDivider(be_plain_font->StringWidth("Name:") + 10);
	fName->SetExplicitMinSize(BSize(320, B_SIZE_UNSET));

	BButton* cancel = new BButton("cancel", "Cancel", new BMessage(B_QUIT_REQUESTED));
	BButton* ok = new BButton("ok", "OK", new BMessage(kMsgOk));
	ok->MakeDefault(true);

	BLayoutBuilder::Group<>(this, B_VERTICAL, B_USE_DEFAULT_SPACING)
		.SetInsets(B_USE_WINDOW_INSETS)
		.Add(fName)
		.AddGroup(B_HORIZONTAL)
			.AddGlue()
			.Add(cancel)
			.Add(ok)
		.End()
	.End();

	if (owner != NULL) {
		BRect frame = owner->Frame();
		MoveTo(frame.left + 80, frame.top + 120);
	} else
		CenterOnScreen();
	fName->MakeFocus(true);
	fName->TextView()->SelectAll();
}


NameDialog::~NameDialog()
{
	delete fReply;
}


void
NameDialog::MessageReceived(BMessage* message)
{
	if (message->what == kMsgOk) {
		BString name(fName->Text());
		name.Trim();
		if (name.Length() > 0 && name.FindFirst('/') < 0) {
			BMessage answer(*fReply);
			answer.AddString("name", name);
			fOwner.SendMessage(&answer);
			PostMessage(B_QUIT_REQUESTED);
		}
		return;
	}
	BWindow::MessageReceived(message);
}
