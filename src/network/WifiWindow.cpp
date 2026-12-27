/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WifiWindow.h"

#include <string.h>

#include <Button.h>
#include <Font.h>
#include <GroupLayout.h>
#include <InterfaceDefs.h>
#include <ListView.h>
#include <Message.h>
#include <Messenger.h>
#include <NetworkDevice.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "NetworkDefs.h"
#include "NetworkWifi.h"
#include "WifiNetworks.h"
#include "NocturneScreenFit.h"
#include "WifiItem.h"


WifiWindow::WifiWindow(const BMessenger& target)
	:
	BWindow(BRect(200, 120, 640, 560), "Wi-Fi", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fTarget(target)
{
	BStringView* title = new BStringView("title", "Join a Wi-Fi network");
	BFont titleFont(be_bold_font);
	titleFont.SetSize(be_bold_font->Size() * 1.25f);
	title->SetFont(&titleFont);
	title->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);

	fList = new BListView("networks");
	fList->SetSelectionMessage(new BMessage(kMsgWifiPick));
	BScrollView* scroll = new BScrollView("scroll", fList, 0, false, true);
	scroll->SetExplicitMinSize(BSize(380, 220));

	fPassword = new BTextControl("password", "Password", "", NULL);
	fPassword->TextView()->HideTyping(true);

	fStatus = new BStringView("status", "");
	fStatus->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	fStatus->SetHighUIColor(B_PANEL_TEXT_COLOR, B_LIGHTEN_1_TINT);

	fJoin = new BButton("Join", new BMessage(kMsgWifiJoin));
	fLeave = new BButton("Disconnect", new BMessage(kMsgWifiLeave));
	fJoin->MakeDefault(true);

	BGroupLayout* root = new BGroupLayout(B_VERTICAL, 12);
	root->SetInsets(18, 16, 18, 16);
	SetLayout(root);
	GetLayout()->View()->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	root->AddView(title);
	root->AddView(scroll);
	root->AddView(fPassword);
	root->AddView(fStatus);
	BView* buttons = new BView("buttons", 0);
	buttons->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
	buttonsLayout->SetInsets(0);
	buttons->SetLayout(buttonsLayout);
	buttonsLayout->AddView(fJoin);
	buttonsLayout->AddView(fLeave);
	buttonsLayout->AddView(new BButton("Close", new BMessage(B_QUIT_REQUESTED)));
	buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	root->AddView(buttons);

	if (!FindWirelessDevice(fDevice))
		fStatus->SetText("Haiku found no Wi-Fi adapter.");
	_Fill(BString());

	Nocturne::FitWindowToScreen(this);
}


void
WifiWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgWifiPick:
			_UpdateControls();
			break;
		case kMsgWifiJoin:
			_Join();
			break;
		case kMsgWifiLeave:
			_Leave();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


bool
WifiWindow::QuitRequested()
{
	fTarget.SendMessage(kMsgWifiClosed);
	return true;
}


void
WifiWindow::_Fill(const BString& keepName)
{
	fList->MakeEmpty();
	fNetworks.clear();
	fConnected = "";
	if (fDevice.Length() > 0) {
		ListNetworks(fDevice, fNetworks);
		fConnected = ConnectedNetworkName(fDevice);
	}
	int32 select = 0;
	for (size_t i = 0; i < fNetworks.size(); i++) {
		bool connected = fConnected == fNetworks[i].name;
		fList->AddItem(new WifiItem(fNetworks[i], connected));
		if (keepName.Length() > 0 ? keepName == fNetworks[i].name
				: (connected && select == 0))
			select = static_cast<int32>(i);
	}
	if (!fNetworks.empty())
		fList->Select(select);
	_UpdateControls();
}


const wireless_network*
WifiWindow::_Selected()
{
	int32 index = fList->CurrentSelection();
	if (index < 0 || static_cast<size_t>(index) >= fNetworks.size())
		return NULL;
	return &fNetworks[index];
}


void
WifiWindow::_UpdateControls()
{
	const wireless_network* network = _Selected();
	bool connected = network != NULL && fConnected == network->name;
	fPassword->SetEnabled(network != NULL && !NetworkIsOpen(*network) && !connected);
	fJoin->SetEnabled(network != NULL && !connected);
	fLeave->SetEnabled(connected);
	if (network != NULL && !connected && !NetworkIsOpen(*network))
		fPassword->MakeFocus(true);
}


void
WifiWindow::_Finish(const BString& text, const BString& name)
{
	fStatus->SetText(text.String());
	fPassword->SetText("");
	_Fill(name);
	fTarget.SendMessage(kMsgTick);
}


void
WifiWindow::_Join()
{
	const wireless_network* network = _Selected();
	if (network == NULL)
		return;
	BString name = network->name;
	BString password = fPassword->Text();
	if (!NetworkIsOpen(*network) && password.Length() == 0) {
		fStatus->SetText("Enter the password of this network first.");
		fPassword->MakeFocus(true);
		return;
	}
	fStatus->SetText(BString("Connecting to ") << name << B_UTF8_ELLIPSIS);
	UpdateIfNeeded();
	BNetworkDevice device(fDevice.String());
	status_t status = device.JoinNetwork(*network,
		NetworkIsOpen(*network) ? NULL : password.String());
	BString text;
	if (status == B_OK)
		text << "Connected to " << name << ".";
	else
		text << "Could not connect to " << name << ": " << strerror(status);
	_Finish(text, name);
}


void
WifiWindow::_Leave()
{
	const wireless_network* network = _Selected();
	if (network == NULL)
		return;
	BString name = network->name;
	BNetworkDevice device(fDevice.String());
	status_t status = device.LeaveNetwork(*network);
	BString text;
	if (status == B_OK)
		text << "Disconnected from " << name << ".";
	else
		text << "Could not disconnect from " << name << ": " << strerror(status);
	_Finish(text, name);
}
