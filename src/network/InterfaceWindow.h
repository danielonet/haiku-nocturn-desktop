/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INTERFACE_WINDOW_H
#define INTERFACE_WINDOW_H


#include <CheckBox.h>
#include <MenuField.h>
#include <Message.h>
#include <Messenger.h>
#include <RadioButton.h>
#include <String.h>
#include <TextControl.h>
#include <Window.h>

#include "NocturneLog.h"


class InterfaceWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "InterfaceWindow")
	InterfaceWindow(const BMessenger& target);
	virtual void MessageReceived(BMessage* message);
	virtual bool QuitRequested();

private:
	BString _Device();
	void _Load();
	void _UpdateEnabled();
	void _Apply();

	BMessenger fTarget;
	BMenuField* fDevices;
	BRadioButton* fAutomatic;
	BRadioButton* fManual;
	BTextControl* fAddress;
	BTextControl* fMask;
	BTextControl* fGateway;
	BTextControl* fMtu;
	BCheckBox* fIpv6;
	BCheckBox* fEnabled;
};


#endif	// INTERFACE_WINDOW_H
