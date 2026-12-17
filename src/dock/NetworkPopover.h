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

#include "GlassPanel.h"
#include "NocturneLog.h"
#include "NocturnePaths.h"


namespace {

const uint32 kPopoverMsgTick = 'pptk';
const uint32 kPopoverMsgJoin = 'ppjn';
const uint32 kPopoverMsgWifi = 'ppwf';
const uint32 kPopoverMsgSettings = 'ppst';
const float kPopoverWidth = 330;
const float kRowsTop = 103;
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


struct PopoverRow {
	BString name;
	BString detail;
	uint8 signal;
	bool connected;
	bool locked;
};


// The popover's drawing: the connection with the Wi-Fi switch, the networks, the settings link.
// Everything is drawn here, so the panel looks like the rest of the top bar.
class PopoverView : public BView {
public:
	PopoverView(BRect frame)
		:
		BView(frame, "popover", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
		fWireless(false),
		fWifiOn(false),
		fHover(-1),
		fBackdrop(NULL)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~PopoverView()
	{
		delete fBackdrop;
	}

	// the copy of the desktop behind the panel, see GlassPanel.h; the view owns it
	void
	SetBackdrop(BBitmap* backdrop)
	{
		delete fBackdrop;
		fBackdrop = backdrop;
		Invalidate();
	}

	void
	SetContent(const BString& title, const BString& detail, bool wireless, bool wifiOn,
		const std::vector<PopoverRow>& rows, const BString& status)
	{
		fTitle = title;
		fDetail = detail;
		fWireless = wireless;
		fWifiOn = wifiOn;
		fRows = rows;
		fStatus = status;
		if (fHover >= static_cast<int32>(fRows.size()))
			fHover = -1;
		Invalidate();
	}

	// The height the content needs for its width.
	float
	PreferredHeight() const
	{
		float height = 74;
		if (fWireless) {
			height += 1 + 28;
			height += std::max<size_t>(1, fRows.size()) * 44;
			if (fStatus.Length() > 0)
				height += 22;
		}
		return height + 1 + 44;
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color raised = PopoverBlend(panel, text, 0.08f);
		rgb_color line = PopoverBlend(panel, text, 0.16f);
		if (fBackdrop != NULL) {
			// over the glass the boxes and lines are the text color, faint
			raised = text;
			raised.alpha = 30;
			line = text;
			line.alpha = 44;
		}
		rgb_color quiet = PopoverBlend(text, panel, 0.45f);
		rgb_color faint = PopoverBlend(text, panel, 0.8f);
		BRect bounds = Bounds();

		if (fBackdrop != NULL)
			DrawGlassPanel(this, fBackdrop, panel);
		else {
			SetDrawingMode(B_OP_COPY);
			SetHighColor(panel);
			FillRect(bounds);
			SetHighColor(line);
			StrokeRect(bounds);
		}

		// the connection: a tile, its name and address, and the Wi-Fi switch
		float y = 14;
		SetHighColor(raised);
		FillRoundRect(BRect(14, y, 14 + 40, y + 40), 10, 10);
		_DrawSignalGlyph(BPoint(34, y + 28), fWireless, accent, faint);
		BFont big(be_bold_font);
		big.SetSize(be_bold_font->Size() * 1.2f);
		SetFont(&big);
		SetHighColor(text);
		DrawString(fTitle.String(), BPoint(66, y + 17));
		SetFont(be_plain_font);
		SetHighColor(quiet);
		DrawString(fDetail.String(), BPoint(66, y + 35));
		if (fWireless)
			_DrawSwitch(_SwitchRect(), fWifiOn, accent, panel, text, faint);

		float top = 74;
		if (fWireless) {
			SetHighColor(line);
			StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
			top += 1;
			SetHighColor(quiet);
			BFont small(be_plain_font);
			small.SetSize(be_plain_font->Size() * 0.85f);
			SetFont(&small);
			DrawString("NETWORKS", BPoint(18, top + 19));
			SetFont(be_plain_font);
			top += 28;

			if (fRows.empty()) {
				SetHighColor(quiet);
				DrawString(fStatus.Length() > 0 ? fStatus.String() : "No networks found",
					BPoint(18, top + 26));
				top += 44;
			}
			for (size_t i = 0; i < fRows.size(); i++) {
				BRect row = _RowRect(i, top);
				const PopoverRow& item = fRows[i];
				if (static_cast<int32>(i) == fHover || item.connected) {
					SetHighColor(raised);
					FillRoundRect(row.InsetByCopy(6, 2), 8, 8);
				}
				SetHighColor(item.connected ? make_color(0x4c, 0xc2, 0x7a) : faint);
				FillEllipse(BPoint(row.left + 20, row.top + 22), 4, 4);
				BFont bold(be_bold_font);
				SetFont(&bold);
				SetHighColor(text);
				DrawString(item.name.String(), BPoint(row.left + 36, row.top + 19));
				SetFont(be_plain_font);
				SetHighColor(quiet);
				DrawString(item.detail.String(), BPoint(row.left + 36, row.top + 35));

				float right = row.right - 20;
				_DrawBars(right - 26, row.top + 28, item.signal, text, faint);
				if (item.locked)
					_DrawLock(BPoint(right - 42, row.top + 22), quiet);
				top = row.bottom + 1;
			}
			if (fStatus.Length() > 0 && !fRows.empty()) {
				SetHighColor(quiet);
				DrawString(fStatus.String(), BPoint(18, top + 14));
				top += 22;
			}
		}

		SetHighColor(line);
		StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
		SetHighColor(accent);
		DrawString("Network settings" B_UTF8_ELLIPSIS, BPoint(18, top + 27));
		fLinkRect = BRect(0, top + 1, bounds.right, bounds.bottom);
	}

	virtual void
	MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
	{
		int32 hover = _RowAt(where);
		if (transit == B_EXITED_VIEW)
			hover = -1;
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		if (fWireless && _SwitchRect().InsetByCopy(-6, -6).Contains(where)) {
			Window()->PostMessage(kPopoverMsgWifi);
			return;
		}
		int32 row = _RowAt(where);
		if (row >= 0) {
			BMessage message(kPopoverMsgJoin);
			message.AddInt32("index", row);
			Window()->PostMessage(&message);
			return;
		}
		if (fLinkRect.Contains(where))
			Window()->PostMessage(kPopoverMsgSettings);
	}

private:
	BRect
	_SwitchRect() const
	{
		return BRect(Bounds().right - 14 - 40, 24, Bounds().right - 14, 24 + 22);
	}

	// The rows start under the "NETWORKS" label.
	BRect
	_RowRect(size_t index, float top) const
	{
		return BRect(0, top, Bounds().right, top + 43);
	}

	int32
	_RowAt(BPoint where) const
	{
		if (!fWireless)
			return -1;
		for (size_t i = 0; i < fRows.size(); i++) {
			if (_RowRect(i, kRowsTop + i * 44).Contains(where))
				return static_cast<int32>(i);
		}
		return -1;
	}

	void
	_DrawSwitch(BRect rect, bool on, rgb_color accent, rgb_color panel, rgb_color text,
		rgb_color faint)
	{
		SetHighColor(on ? accent : faint);
		FillRoundRect(rect, 11, 11);
		float knobLeft = on ? rect.right - 19 : rect.left + 3;
		SetHighColor(on ? panel : text);
		FillEllipse(BRect(knobLeft, rect.top + 3, knobLeft + 16, rect.top + 19));
	}

	// Wi-Fi arcs, or a plug for a cable, in the connection tile.
	void
	_DrawSignalGlyph(BPoint at, bool wireless, rgb_color accent, rgb_color faint)
	{
		SetHighColor(accent);
		if (!wireless) {
			FillRoundRect(BRect(at.x - 9, at.y - 14, at.x + 9, at.y - 2), 3, 3);
			FillRect(BRect(at.x - 3, at.y - 2, at.x + 3, at.y + 2));
			return;
		}
		SetPenSize(2.5f);
		for (int32 i = 1; i <= 3; i++) {
			float radius = 5.0f + i * 5.0f;
			StrokeArc(at, radius, radius, 45, 90);
		}
		SetPenSize(1);
		FillEllipse(BRect(at.x - 2.5f, at.y - 2.5f, at.x + 2.5f, at.y + 2.5f));
	}

	void
	_DrawBars(float left, float bottom, uint8 signal, rgb_color text, rgb_color faint)
	{
		int32 level = (static_cast<int32>(signal) + 24) / 25;
		for (int32 i = 0; i < 4; i++) {
			float height = 5 + i * 3;
			SetHighColor(i < level ? text : faint);
			FillRoundRect(BRect(left + i * 7, bottom - height, left + i * 7 + 4, bottom), 1, 1);
		}
	}

	void
	_DrawLock(BPoint at, rgb_color color)
	{
		SetHighColor(color);
		SetPenSize(1.5f);
		StrokeArc(BPoint(at.x, at.y - 3), 3, 3, 0, 180);
		SetPenSize(1);
		FillRoundRect(BRect(at.x - 4, at.y - 3, at.x + 4, at.y + 4), 1.5f, 1.5f);
	}

	BString fTitle;
	BString fDetail;
	BString fStatus;
	bool fWireless;
	bool fWifiOn;
	std::vector<PopoverRow> fRows;
	int32 fHover;
	BRect fLinkRect;
	BBitmap* fBackdrop;
};


class NetworkPopover : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "NetworkPopover")
	NetworkPopover(BPoint screenPoint)
		:
		BWindow(BRect(screenPoint.x, screenPoint.y, screenPoint.x + kPopoverWidth,
				screenPoint.y + 200),
			"Network", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
		fRunner(NULL),
		fAnchor(screenPoint),
		fHasWireless(false)
	{
		fView = new PopoverView(Bounds());
		AddChild(fView);
		fHasWireless = _FindWireless();
		if (fHasWireless) {
			BNetworkDevice device(fDevice.String());
			// no waiting: the list fills in on the next ticks
			device.Scan(false, true);
		}
		_Refresh();
		// the panel is not shown yet, so the screen behind it can be copied now
		fView->SetBackdrop(CaptureGlassBackdrop(Frame(), kPopoverWidth));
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
			{
				int32 index;
				if (message->FindInt32("index", &index) == B_OK)
					_Join(index);
				break;
			}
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

	// The first connected interface, for the header.
	void
	_Header(BString& title, BString& detail)
	{
		BNetworkRoster& roster = BNetworkRoster::Default();
		uint32 cookie = 0;
		BNetworkInterface interface;
		title = "Not connected";
		detail = "No network connection";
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
					detail << "  \xc2\xb7  Connected";
				}
			} else
				detail << "  \xc2\xb7  Cable";
			break;
		}
	}

	void
	_Refresh()
	{
		BString title, detail;
		_Header(title, detail);
		std::vector<PopoverRow> rows;
		bool wifiOn = false;
		if (fHasWireless) {
			BNetworkInterface interface(fDevice.String());
			wifiOn = (interface.Flags() & IFF_UP) != 0;

			BString connected;
			BNetworkDevice device(fDevice.String());
			uint32 cookie = 0;
			wireless_network associated;
			if (device.GetNextAssociatedNetwork(cookie, associated) == B_OK)
				connected = associated.name;

			std::vector<wireless_network> networks;
			wireless_network* found = NULL;
			uint32 count = 0;
			if (wifiOn && device.GetNetworks(found, count) == B_OK) {
				for (uint32 i = 0; i < count; i++) {
					if (found[i].name[0] == '\0')
						continue;
					bool known = false;
					for (size_t j = 0; j < networks.size(); j++) {
						if (strncmp(networks[j].name, found[i].name, sizeof(found[i].name))
								!= 0)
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
			for (size_t i = 0; i < fNetworks.size() && static_cast<int32>(i) < kPopoverMaxRows;
					i++) {
				PopoverRow row;
				row.name = fNetworks[i].name;
				row.detail = PopoverSecurity(fNetworks[i]);
				row.connected = connected == fNetworks[i].name;
				if (row.connected)
					row.detail << "  \xc2\xb7  Connected";
				else if ((fNetworks[i].flags & B_NETWORK_IS_PERSISTENT) != 0)
					row.detail << "  \xc2\xb7  Saved";
				row.signal = fNetworks[i].signal_strength;
				row.locked = !PopoverIsOpen(fNetworks[i]);
				rows.push_back(row);
			}
			fConnected = connected;
			if (!wifiOn)
				fStatus = "Wi-Fi is off";
			else if (rows.empty() && fStatus.Length() == 0)
				fStatus = "Searching for networks\xe2\x80\xa6";
			else if (!rows.empty() && !fStatus.StartsWith("Connecting")
					&& !fStatus.StartsWith("Could not"))
				fStatus = "";
		}
		fView->SetContent(title, detail, fHasWireless, wifiOn, rows, fStatus);
		_Fit();
	}

	// Sizes the window to the content and keeps it on the screen.
	void
	_Fit()
	{
		BRect screen = BScreen(this).Frame();
		float x = std::min(fAnchor.x, screen.right - kPopoverWidth - 8);
		MoveTo(std::max(x, screen.left + 8), fAnchor.y);
		ResizeTo(kPopoverWidth, fView->PreferredHeight());
	}

	void
	_ToggleWifi()
	{
		BNetworkInterface interface(fDevice.String());
		uint32 flags = interface.Flags();
		bool turnOn = (flags & IFF_UP) == 0;
		interface.SetFlags(turnOn ? (flags | IFF_UP) : (flags & ~IFF_UP));
		fStatus = turnOn ? "Searching for networks\xe2\x80\xa6" : "Wi-Fi is off";
		_Refresh();
	}

	void
	_Join(int32 index)
	{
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
		fStatus = "Connecting to ";
		fStatus << network.name << "\xe2\x80\xa6";
		_Refresh();
		UpdateIfNeeded();
		BNetworkDevice device(fDevice.String());
		status_t status = device.JoinNetwork(network);
		if (status == B_OK)
			PostMessage(B_QUIT_REQUESTED);
		else {
			fStatus = "Could not connect to ";
			fStatus << network.name;
			_Refresh();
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
	PopoverView* fView;
	BPoint fAnchor;
	BString fDevice;
	BString fConnected;
	BString fStatus;
	bool fHasWireless;
	std::vector<wireless_network> fNetworks;
};


}	// namespace


#endif	// NETWORK_POPOVER_H
