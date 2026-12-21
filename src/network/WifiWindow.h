/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WIFI_WINDOW_H
#define WIFI_WINDOW_H


#include <vector>

#include <Button.h>
#include <ListView.h>
#include <Message.h>
#include <Messenger.h>
#include <NetworkDevice.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include "NocturneLog.h"


class WifiWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "WifiWindow")
	WifiWindow(const BMessenger& target);
	virtual void MessageReceived(BMessage* message);
	virtual bool QuitRequested();

private:
	// Lists the networks again; keepName stays selected, else the connected one, else the first.
	void _Fill(const BString& keepName);
	const wireless_network* _Selected();
	void _UpdateControls();
	void _Finish(const BString& text, const BString& name);
	void _Join();
	void _Leave();

	BMessenger fTarget;
	BString fDevice;
	BString fConnected;
	std::vector<wireless_network> fNetworks;
	BListView* fList;
	BTextControl* fPassword;
	BStringView* fStatus;
	BButton* fJoin;
	BButton* fLeave;
};


#endif	// WIFI_WINDOW_H
