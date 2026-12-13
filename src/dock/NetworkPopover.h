/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_POPOVER_H
#define NETWORK_POPOVER_H


// The small panel under the top bar's network widget: the connection, the Wi-Fi networks
// nearby (a click joins one the computer knows) and a button for Nocturne Network.

#include <string.h>
#include <net/if.h>
#include <vector>

#include <Application.h>
#include <Button.h>
#include <CheckBox.h>
#include <GroupLayout.h>
#include <ListItem.h>
#include <ListView.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <Path.h>
#include <Entry.h>
#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <Roster.h>
#include <Screen.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <Window.h>

#include "NocturnePaths.h"


namespace {

const uint32 kPopoverMsgTick = 'pptk';
const uint32 kPopoverMsgJoin = 'ppjn';
const uint32 kPopoverMsgWifi = 'ppwf';
const uint32 kPopoverMsgSettings = 'ppst';
const float kPopoverRowHeight = 40;
const int32 kPopoverMaxRows = 5;


rgb_color
PopoverBlend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}


const char*
PopoverSecurity(const wireless_network& network)
{
	switch (network.authentication_mode) {
		case B_NETWORK_AUTHENTICATION_NONE:
			return (network.flags & B_NETWORK_IS_ENCRYPTED) != 0 ? "Protected" : "Open";
		case B_NETWORK_AUTHENTICATION_WEP:
			return "WEP";
		case B_NETWORK_AUTHENTICATION_WPA:
			return "WPA";
		case B_NETWORK_AUTHENTICATION_WPA2:
			return "WPA2";
		case B_NETWORK_AUTHENTICATION_EAP:
			return "WPA Enterprise";
	}
	return "Unknown";
}


bool
PopoverIsOpen(const wireless_network& network)
{
	return network.authentication_mode == B_NETWORK_AUTHENTICATION_NONE
		&& (network.flags & B_NETWORK_IS_ENCRYPTED) == 0;
}


// One network in the list: a dot, the name, the security and the signal bars.
class PopoverItem : public BListItem {
public:
	PopoverItem(const wireless_network& network, bool connected)
		:
		BListItem(),
		fName(network.name),
		fDetail(PopoverSecurity(network)),
		fSignal(network.signal_strength),
		fConnected(connected)
	{
		if (connected)
			fDetail << "  \xc2\xb7  Connected";
		else if ((network.flags & B_NETWORK_IS_PERSISTENT) != 0)
			fDetail << "  \xc2\xb7  Saved";
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(kPopoverRowHeight);
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		rgb_color background = IsSelected() ? ui_color(B_MENU_SELECTION_BACKGROUND_COLOR)
			: ui_color(B_MENU_BACKGROUND_COLOR);
		rgb_color text = IsSelected() ? ui_color(B_MENU_SELECTED_ITEM_TEXT_COLOR)
			: ui_color(B_MENU_ITEM_TEXT_COLOR);

		owner->SetHighColor(background);
		owner->FillRect(frame);
		owner->SetDrawingMode(B_OP_COPY);

		owner->SetHighColor(fConnected ? make_color(0x4c, 0xc2, 0x7a)
			: PopoverBlend(text, background, 0.8f));
		owner->FillEllipse(BPoint(frame.left + 14, frame.top + 20), 4, 4);

		BFont bold(be_bold_font);
		owner->SetFont(&bold);
		owner->SetHighColor(text);
		owner->DrawString(fName.String(), BPoint(frame.left + 30, frame.top + 17));
		owner->SetFont(be_plain_font);
		owner->SetHighColor(PopoverBlend(text, background, 0.45f));
		owner->DrawString(fDetail.String(), BPoint(frame.left + 30, frame.top + 33));

		int32 level = (static_cast<int32>(fSignal) + 24) / 25;
		for (int32 i = 0; i < 4; i++) {
			float height = 5 + i * 4;
			float left = frame.right - 14 - (4 - i) * 7;
			owner->SetHighColor(i < level ? text : PopoverBlend(text, background, 0.8f));
			owner->FillRoundRect(BRect(left, frame.top + 27 - height, left + 4, frame.top + 27),
				1, 1);
		}
	}

private:
	BString fName;
	BString fDetail;
	uint8 fSignal;
	bool fConnected;
};


class NetworkPopover : public BWindow {
public:
	NetworkPopover(BPoint screenPoint)
		:
		BWindow(BRect(screenPoint.x, screenPoint.y, screenPoint.x + 300, screenPoint.y + 200),
			"Network", B_BORDERED_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS
				| B_AUTO_UPDATE_SIZE_LIMITS,
			B_ALL_WORKSPACES),
		fRunner(NULL),
		fList(NULL),
		fScroll(NULL),
		fWifi(NULL),
		fAnchor(screenPoint)
	{
		fHasWireless = _FindWireless();

		fTitle = new BStringView("title", "");
		BFont titleFont(be_bold_font);
		titleFont.SetSize(be_bold_font->Size() * 1.15f);
		fTitle->SetFont(&titleFont);
		fDetail = new BStringView("detail", "");
		fDetail->SetHighUIColor(B_MENU_ITEM_TEXT_COLOR, B_LIGHTEN_1_TINT);
		fStatus = new BStringView("status", "");
		fStatus->SetHighUIColor(B_MENU_ITEM_TEXT_COLOR, B_LIGHTEN_1_TINT);

		BGroupLayout* root = new BGroupLayout(B_VERTICAL, 8);
		root->SetInsets(14, 12, 14, 12);
		SetLayout(root);
		root->View()->SetViewUIColor(B_MENU_BACKGROUND_COLOR);
		root->AddView(fTitle);
		root->AddView(fDetail);

		if (fHasWireless) {
			fWifi = new BCheckBox("wifi", "Wi-Fi", new BMessage(kPopoverMsgWifi));
			root->AddView(fWifi);
			fList = new BListView("networks");
			fList->SetSelectionMessage(new BMessage(kPopoverMsgJoin));
			fScroll = new BScrollView("scroll", fList, 0, false, true, B_NO_BORDER);
			fScroll->SetExplicitMinSize(BSize(272, kPopoverRowHeight));
			root->AddView(fScroll);
			root->AddView(fStatus);
		}

		BButton* settings = new BButton("Network settings" B_UTF8_ELLIPSIS,
			new BMessage(kPopoverMsgSettings));
		BView* buttons = new BView("buttons", 0);
		buttons->SetViewUIColor(B_MENU_BACKGROUND_COLOR);
		BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
		buttonsLayout->SetInsets(0);
		buttons->SetLayout(buttonsLayout);
		buttonsLayout->AddView(settings);
		buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
		buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		root->AddView(buttons);

		if (fHasWireless) {
			BNetworkDevice device(fDevice.String());
			// no waiting: the list fills in on the next ticks
			device.Scan(false, true);
		}
		_Refresh();
		_Place();
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kPopoverMsgTick), 2000000);
	}

	~NetworkPopover()
	{
		delete fRunner;
	}

	virtual void
	WindowActivated(bool active)
	{
		if (!active)
			PostMessage(B_QUIT_REQUESTED);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kPopoverMsgTick:
				_Refresh();
				break;
			case kPopoverMsgJoin:
				_Join();
				break;
			case kPopoverMsgWifi:
				_ToggleWifi();
				break;
			case kPopoverMsgSettings:
				_OpenPanel(NULL);
				PostMessage(B_QUIT_REQUESTED);
				break;
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	bool
	_FindWireless()
	{
		BNetworkRoster& roster = BNetworkRoster::Default();
		uint32 cookie = 0;
		BNetworkInterface interface;
		while (roster.GetNextInterface(&cookie, interface) == B_OK) {
			BNetworkDevice device(interface.Name());
			if (device.IsWireless()) {
				fDevice = interface.Name();
				return true;
			}
		}
		return false;
	}

	void
	_Place()
	{
		// keep the popover on the screen when the widget is near the right edge
		BRect screen = BScreen(this).Frame();
		BRect frame = Frame();
		float x = std::min(fAnchor.x, screen.right - frame.Width() - 8);
		MoveTo(std::max(x, screen.left + 8), fAnchor.y);
	}

	// The first connected interface, for the header.
	void
	_Header()
	{
		BNetworkRoster& roster = BNetworkRoster::Default();
		uint32 cookie = 0;
		BNetworkInterface interface;
		BString title("Not connected");
		BString detail("No network connection");
		while (roster.GetNextInterface(&cookie, interface) == B_OK) {
			if ((interface.Flags() & IFF_LOOPBACK) != 0)
				continue;
			int32 index = interface.FindFirstAddress(AF_INET);
			BNetworkInterfaceAddress address;
			BString text;
			if (index >= 0 && interface.GetAddressAt(index, address) == B_OK)
				text = address.Address().ToString(false);
			bool connected = (interface.Flags() & IFF_UP) != 0 && interface.HasLink()
				&& text.Length() > 0 && text != "0.0.0.0";
			if (!connected)
				continue;
			BNetworkDevice device(interface.Name());
			title = interface.Name();
			if (title.StartsWith("/dev/net/"))
				title.Remove(0, 9);
			detail = text;
			if (device.IsWireless()) {
				uint32 networkCookie = 0;
				wireless_network network;
				if (device.GetNextAssociatedNetwork(networkCookie, network) == B_OK) {
					title = network.name;
					detail << "  \xc2\xb7  Wi-Fi";
				}
			} else
				detail << "  \xc2\xb7  Cable";
			break;
		}
		fTitle->SetText(title.String());
		fDetail->SetText(detail.String());
	}

	void
	_Refresh()
	{
		_Header();
		if (!fHasWireless)
			return;

		BNetworkInterface interface(fDevice.String());
		fWifi->SetValue((interface.Flags() & IFF_UP) != 0 ? B_CONTROL_ON : B_CONTROL_OFF);

		BString connected;
		BNetworkDevice device(fDevice.String());
		uint32 cookie = 0;
		wireless_network associated;
		if (device.GetNextAssociatedNetwork(cookie, associated) == B_OK)
			connected = associated.name;

		std::vector<wireless_network> networks;
		wireless_network* found = NULL;
		uint32 count = 0;
		if ((interface.Flags() & IFF_UP) != 0 && device.GetNetworks(found, count) == B_OK) {
			for (uint32 i = 0; i < count; i++) {
				if (found[i].name[0] == '\0')
					continue;
				bool known = false;
				for (size_t j = 0; j < networks.size(); j++) {
					if (strncmp(networks[j].name, found[i].name, sizeof(found[i].name)) != 0)
						continue;
					known = true;
					if (found[i].signal_strength > networks[j].signal_strength)
						networks[j] = found[i];
					break;
				}
				if (!known)
					networks.push_back(found[i]);
			}
			delete[] found;
		}
		for (size_t i = 1; i < networks.size(); i++) {
			for (size_t j = i; j > 0
					&& networks[j].signal_strength > networks[j - 1].signal_strength; j--)
				std::swap(networks[j], networks[j - 1]);
		}

		fNetworks = networks;
		fList->MakeEmpty();
		for (size_t i = 0; i < fNetworks.size(); i++)
			fList->AddItem(new PopoverItem(fNetworks[i], connected == fNetworks[i].name));
		fConnected = connected;
		int32 rows = std::max<int32>(1, std::min<int32>(fNetworks.size(), kPopoverMaxRows));
		fScroll->SetExplicitMinSize(BSize(272, rows * kPopoverRowHeight));
		fScroll->SetExplicitMaxSize(BSize(272, rows * kPopoverRowHeight));
		if (fNetworks.empty() && fStatus->Text()[0] == '\0')
			fStatus->SetText((interface.Flags() & IFF_UP) != 0 ? "Searching for networks\xe2\x80\xa6"
				: "Wi-Fi is off");
		else if (!fNetworks.empty() && strncmp(fStatus->Text(), "Searching", 9) == 0)
			fStatus->SetText("");
	}

	void
	_ToggleWifi()
	{
		BNetworkInterface interface(fDevice.String());
		uint32 flags = interface.Flags();
		bool on = fWifi->Value() == B_CONTROL_ON;
		interface.SetFlags(on ? (flags | IFF_UP) : (flags & ~IFF_UP));
		fStatus->SetText(on ? "Searching for networks\xe2\x80\xa6" : "Wi-Fi is off");
	}

	void
	_Join()
	{
		int32 index = fList->CurrentSelection();
		if (index < 0 || static_cast<size_t>(index) >= fNetworks.size())
			return;
		wireless_network network = fNetworks[index];
		if (fConnected == network.name)
			return;
		bool saved = (network.flags & B_NETWORK_IS_PERSISTENT) != 0;
		if (!PopoverIsOpen(network) && !saved) {
			// a new protected network needs its password: Nocturne Network asks for it
			_OpenPanel("--join");
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BString text("Connecting to ");
		text << network.name << "\xe2\x80\xa6";
		fStatus->SetText(text.String());
		UpdateIfNeeded();
		BNetworkDevice device(fDevice.String());
		status_t status = device.JoinNetwork(network);
		if (status == B_OK)
			PostMessage(B_QUIT_REQUESTED);
		else {
			text = "Could not connect to ";
			text << network.name;
			fStatus->SetText(text.String());
		}
	}

	void
	_OpenPanel(const char* argument)
	{
		BPath path;
		Nocturne::FindNocturneFile("apps/Nocturne/NocturneNetwork", path);
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) != B_OK)
			return;
		if (argument != NULL)
			be_roster->Launch(&ref, 1, &argument);
		else
			be_roster->Launch(&ref);
	}

	BMessageRunner* fRunner;
	BListView* fList;
	BScrollView* fScroll;
	BCheckBox* fWifi;
	BStringView* fTitle;
	BStringView* fDetail;
	BStringView* fStatus;
	BPoint fAnchor;
	BString fDevice;
	BString fConnected;
	bool fHasWireless;
	std::vector<wireless_network> fNetworks;
};


}	// namespace


#endif	// NETWORK_POPOVER_H
