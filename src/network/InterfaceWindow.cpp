/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InterfaceWindow.h"

#include <net/if.h>
#include <stdlib.h>
#include <string.h>

#include <Alert.h>
#include <Button.h>
#include <CheckBox.h>
#include <GroupLayout.h>
#include <InterfaceDefs.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "NetworkConfig.h"
#include "NetworkDefs.h"
#include "NetworkText.h"
#include "NocturneScreenFit.h"


InterfaceWindow::InterfaceWindow(const BMessenger& target)
	:
	BWindow(BRect(200, 160, 600, 460), "Configure an interface", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS),
	fTarget(target)
{
	BPopUpMenu* menu = new BPopUpMenu("interfaces");
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		if ((interface.Flags() & IFF_LOOPBACK) != 0)
			continue;
		BMessage* message = new BMessage(kMsgPickInterface);
		message->AddString("device", interface.Name());
		menu->AddItem(new BMenuItem(interface.Name(), message));
	}
	fDevices = new BMenuField("device", "Interface:", menu);
	if (menu->CountItems() > 0)
		menu->ItemAt(0)->SetMarked(true);

	fAutomatic = new BRadioButton("Automatic (DHCP)", new BMessage(kMsgModeChanged));
	fManual = new BRadioButton("Manual", new BMessage(kMsgModeChanged));
	fAddress = new BTextControl("address", "IP address:", "", NULL);
	fMask = new BTextControl("mask", "Subnet mask or prefix:", "", NULL);
	fGateway = new BTextControl("gateway", "Gateway:", "", NULL);
	fMtu = new BTextControl("mtu", "MTU (empty for the default):", "", NULL);
	fEnabled = new BCheckBox("enabled", "Use this interface", NULL);
	fIpv6 = new BCheckBox("ipv6", "Also configure IPv6 automatically", NULL);

	BGroupLayout* root = new BGroupLayout(B_VERTICAL, 8);
	root->SetInsets(14);
	SetLayout(root);
	GetLayout()->View()->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	root->AddView(fDevices);
	root->AddView(fAutomatic);
	root->AddView(fManual);
	root->AddView(fAddress);
	root->AddView(fMask);
	root->AddView(fGateway);
	root->AddView(fMtu);
	root->AddView(fIpv6);
	root->AddView(fEnabled);
	BView* buttons = new BView("buttons", 0);
	buttons->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
	BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
	buttonsLayout->SetInsets(0);
	buttons->SetLayout(buttonsLayout);
	buttonsLayout->AddView(new BButton("Apply", new BMessage(kMsgApplyInterface)));
	buttonsLayout->AddView(new BButton("Close", new BMessage(B_QUIT_REQUESTED)));
	buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	root->AddView(buttons);

	_Load();

	Nocturne::FitWindowToScreen(this);
}


void
InterfaceWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgPickInterface:
			_Load();
			break;
		case kMsgModeChanged:
			_UpdateEnabled();
			break;
		case kMsgApplyInterface:
			_Apply();
			break;
		default:
			BWindow::MessageReceived(message);
	}
}


bool
InterfaceWindow::QuitRequested()
{
	fTarget.SendMessage(kMsgConfigure + 1);
	return true;
}


BString
InterfaceWindow::_Device()
{
	BMenuItem* item = fDevices->Menu()->FindMarked();
	return item != NULL ? BString(item->Label()) : BString();
}


void
InterfaceWindow::_Load()
{
	BString device = _Device();
	InterfaceConfig config = LoadInterfaceConfig(device);
	if (!config.automatic && config.address.Length() == 0)
		config.automatic = true;
	// a fixed address that is not stored yet starts from what the interface has now
	BNetworkInterface interface(device.String());
	int32 index = interface.FindFirstAddress(AF_INET);
	BNetworkInterfaceAddress current;
	if (config.automatic && index >= 0 && interface.GetAddressAt(index, current) == B_OK) {
		fAddress->SetText(current.Address().ToString(false));
		BString prefix;
		prefix << static_cast<int32>(current.Mask().PrefixLength());
		fMask->SetText(prefix);
	} else {
		fAddress->SetText(config.address);
		fMask->SetText(config.mask);
	}
	fGateway->SetText(config.gateway);
	BString mtu;
	if (config.mtu > 0)
		mtu << config.mtu;
	fMtu->SetText(mtu);
	fIpv6->SetValue(config.ipv6 ? B_CONTROL_ON : B_CONTROL_OFF);
	fEnabled->SetValue(config.disabled ? B_CONTROL_OFF : B_CONTROL_ON);
	fAutomatic->SetValue(config.automatic ? B_CONTROL_ON : B_CONTROL_OFF);
	fManual->SetValue(config.automatic ? B_CONTROL_OFF : B_CONTROL_ON);
	_UpdateEnabled();
}


void
InterfaceWindow::_UpdateEnabled()
{
	bool manual = fManual->Value() == B_CONTROL_ON;
	fAddress->SetEnabled(manual);
	fMask->SetEnabled(manual);
	fGateway->SetEnabled(manual);
}


void
InterfaceWindow::_Apply()
{
	BString device = _Device();
	if (device.Length() == 0)
		return;
	InterfaceConfig config;
	config.automatic = fAutomatic->Value() == B_CONTROL_ON;
	config.ipv6 = fIpv6->Value() == B_CONTROL_ON;
	config.disabled = fEnabled->Value() != B_CONTROL_ON;
	BString mtuText = Trimmed(fMtu->Text());
	if (mtuText.Length() > 0) {
		config.mtu = atoi(mtuText.String());
		if (config.mtu < 576 || config.mtu > 9000 || mtuText.Length() > 4) {
			(new BAlert("Invalid", "The MTU is a number between 576 and 9000, such as 1500. "
				"Leave it empty to keep the default.", "OK", NULL, NULL, B_WIDTH_AS_USUAL,
				B_WARNING_ALERT))->Go();
			return;
		}
	}
	if (!config.automatic) {
		config.address = Trimmed(fAddress->Text());
		config.mask = MaskFromText(Trimmed(fMask->Text()));
		config.gateway = Trimmed(fGateway->Text());
		if (!IsIPv4(config.address) || config.mask.Length() == 0
			|| (config.gateway.Length() > 0 && !IsIPv4(config.gateway))) {
			(new BAlert("Invalid", "The IP address, subnet mask and gateway must be "
				"IPv4 addresses such as 192.168.1.10, 255.255.255.0 and 192.168.1.1. The mask "
				"can also be a prefix length such as 24.", "OK", NULL, NULL, B_WIDTH_AS_USUAL,
				B_WARNING_ALERT))->Go();
			return;
		}
	}
	status_t status = SaveInterfaceConfig(device, config);
	BString text;
	if (status == B_OK) {
		if (config.disabled)
			text << device << " is switched off.";
		else {
			text << device << " is set to "
				<< (config.automatic ? "automatic configuration" : "the fixed address")
				<< ". Haiku applies it in a moment.";
		}
	} else
		text << "The settings could not be saved: " << strerror(status);
	(new BAlert("Saved", text.String(), "OK"))->Go();
	fTarget.SendMessage(kMsgTick);
}
