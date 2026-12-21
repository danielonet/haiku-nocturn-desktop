/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_WINDOW_H
#define NETWORK_WINDOW_H


#include <vector>

#include <CardLayout.h>
#include <CheckBox.h>
#include <ListView.h>
#include <Message.h>
#include <MessageRunner.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "CardListView.h"
#include "InterfaceWindow.h"
#include "NocturneLog.h"
#include "WifiWindow.h"


class NetworkWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "NetworkWindow")
	NetworkWindow(int32 page);
	~NetworkWindow();
	virtual void MessageReceived(BMessage* message);

private:
	void _Build();
	BView* _BuildNameForm();
	BView* _BuildServiceForm();
	void _ApplyNames();
	void _ScanWifi();
	void _Refresh();

	BMessageRunner* fRunner;
	InterfaceWindow* fInterfaceWindow;
	WifiWindow* fWifiWindow;
	BTextControl* fHostName;
	BTextControl* fDns;
	BTextControl* fDomain;
	BTextView* fHosts;
	std::vector<BCheckBox*> fServiceBoxes;
	BListView* fSidebar;
	BCardLayout* fPages;
	CardListView* fOverview;
	CardListView* fWifi;
	CardListView* fNames;
	CardListView* fServices;
};


#endif	// NETWORK_WINDOW_H
