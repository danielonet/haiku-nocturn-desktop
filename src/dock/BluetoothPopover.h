/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef BLUETOOTH_POPOVER_H
#define BLUETOOTH_POPOVER_H


// The small panel under the top bar's Bluetooth widget, as in
// design/screens/bluetooth-options.html (option A with the pairing card of option D): a switch
// for being visible to other devices, the devices the computer knows, the devices nearby, and
// a card while one is being paired. Haiku's Bluetooth kit does the work; when a device asks for
// a PIN, Haiku opens its own window for it.

#include <string.h>
#include <vector>

#include <Application.h>
#include <Entry.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <ObjectList.h>
#include <OS.h>
#include <Path.h>
#include <Roster.h>
#include <Screen.h>
#include <String.h>
#include <Window.h>

#include <bluetooth/DiscoveryAgent.h>
#include <bluetooth/DiscoveryListener.h>
#include <bluetooth/LocalDevice.h>
#include <bluetooth/RemoteDevice.h>
#include <bluetooth/bdaddrUtils.h>

#include "GlassPanel.h"
#include "NocturneLog.h"


namespace {

const uint32 kBluetoothMsgTick = 'btTk';
const uint32 kBluetoothMsgSwitch = 'btSw';
const uint32 kBluetoothMsgRow = 'btRw';
const uint32 kBluetoothMsgForget = 'btFg';
const uint32 kBluetoothMsgSettings = 'btSt';
const uint32 kBluetoothMsgCancel = 'btCn';
const uint32 kBluetoothMsgFound = 'btFd';
const uint32 kBluetoothMsgScanned = 'btSd';
const uint32 kBluetoothMsgJobDone = 'btJd';

const float kBluetoothWidth = 330;
const float kBluetoothRowHeight = 44;
const int32 kBluetoothMaxKnown = 5;
const int32 kBluetoothMaxNearby = 4;
const int32 kBluetoothScanSeconds = 12;

// the major device classes of the Bluetooth specification that get their own glyph
const uint32 kBluetoothComputer = 1;
const uint32 kBluetoothPhone = 2;
const uint32 kBluetoothAudio = 4;
const uint32 kBluetoothPeripheral = 5;


// One device in the panel: one the computer knows, or one found nearby.
struct BluetoothDeviceRow {
	BString name;
	BString address;
	uint32 deviceClass;
	bool known;
	bool connected;
};


rgb_color
BluetoothBlend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}


// The sort of device, from its class of device: the major class is bits 8 to 12, and for
// keyboards and mice the minor class says which.
uint32
BluetoothKind(uint32 deviceClass)
{
	uint32 major = (deviceClass >> 8) & 0x1F;
	if (major == kBluetoothPeripheral)
		return 0x100 | ((deviceClass >> 6) & 0x3);
	return major;
}


BString
BluetoothName(const BString& name, const BString& address)
{
	return name.Length() > 0 ? name : address;
}


// The adapter, found once. The kit gives out one object for the whole run of the program.
Bluetooth::LocalDevice*
BluetoothAdapter()
{
	static Bluetooth::LocalDevice* sAdapter = NULL;
	if (sAdapter == NULL && Bluetooth::LocalDevice::GetLocalDeviceCount() > 0)
		sAdapter = Bluetooth::LocalDevice::GetLocalDevice();
	return sAdapter;
}


// A device by its address, tied to the adapter, so that it can be connected and forgotten.
class BluetoothPeer : public Bluetooth::RemoteDevice {
public:
	BluetoothPeer(const BString& address, Bluetooth::LocalDevice* adapter)
		:
		Bluetooth::RemoteDevice(address)
	{
		SetLocalDeviceOwner(adapter);
	}
};


#ifdef NOCTURNE_BLUETOOTH_DEMO

// Made-up devices for trying the panel on a machine without an adapter.
bool
BluetoothPresent()
{
	return true;
}


void
BluetoothReadKnown(std::vector<BluetoothDeviceRow>& rows)
{
	const char* const kNames[] = {"WH-1000XM4", "Keychron K2", "MX Master 3"};
	const uint32 kClasses[] = {0x240404, 0x000540, 0x000580};
	for (int32 i = 0; i < 3; i++) {
		BluetoothDeviceRow row;
		row.name = kNames[i];
		row.address << "00:11:22:33:44:5" << i;
		row.deviceClass = kClasses[i];
		row.known = true;
		row.connected = i == 0;
		rows.push_back(row);
	}
}


void
BluetoothReadNearby(std::vector<BluetoothDeviceRow>& rows)
{
	BluetoothDeviceRow row;
	row.name = "Pixel 8";
	row.address = "AA:BB:CC:DD:EE:FF";
	row.deviceClass = 0x5a020c;
	row.known = false;
	row.connected = false;
	rows.push_back(row);
}

#endif	// NOCTURNE_BLUETOOTH_DEMO


// What the Bluetooth glyph in the top bar shows.
struct BluetoothStatus {
	BluetoothStatus()
		:
		present(false),
		connected(0)
	{
	}

	bool present;
	// an adapter exists; the glyph is not shown without one
	int32 connected;
	// devices that are connected now
};


void
BluetoothReadKnownDevices(std::vector<BluetoothDeviceRow>& rows)
{
#ifdef NOCTURNE_BLUETOOTH_DEMO
	BluetoothReadKnown(rows);
#else
	Bluetooth::LocalDevice* adapter = BluetoothAdapter();
	if (adapter == NULL)
		return;
	BObjectList<Bluetooth::RemoteDevice> devices
		= Bluetooth::RemoteDevice::GetRemoteDevices(adapter);
	for (int32 i = 0; i < devices.CountItems(); i++) {
		Bluetooth::RemoteDevice* device = devices.ItemAt(i);
		if (device == NULL)
			continue;
		BluetoothDeviceRow row;
		row.address = bdaddrUtils::ToString(device->GetBluetoothAddress());
		row.name = BluetoothName(device->GetCachedFriendlyName(), row.address);
		row.deviceClass = device->GetDeviceClass().Record();
		row.known = true;
		row.connected = device->GetConnectionState() == Bluetooth::RemoteDevice::CONNECTED;
		rows.push_back(row);
	}
#endif
}


BluetoothStatus
ReadBluetoothStatus()
{
	BluetoothStatus status;
#ifdef NOCTURNE_BLUETOOTH_DEMO
	status.present = BluetoothPresent();
#else
	status.present = BluetoothAdapter() != NULL;
#endif
	if (!status.present)
		return status;
	std::vector<BluetoothDeviceRow> rows;
	BluetoothReadKnownDevices(rows);
	for (size_t i = 0; i < rows.size(); i++) {
		if (rows[i].connected)
			status.connected++;
	}
	return status;
}


// The glyph of the top bar: the Bluetooth rune in a box 12 wide and 16 high at "at", with an
// amber dot while a device is connected.
void
DrawBluetoothGlyph(BView* view, BPoint at, const BluetoothStatus& status, rgb_color lit,
	rgb_color dim, rgb_color accent)
{
	BPoint points[6] = {BPoint(1.5f, 4.5f), BPoint(10, 12), BPoint(6, 16), BPoint(6, 0),
		BPoint(10, 4), BPoint(1.5f, 11.5f)};
	view->SetHighColor(status.connected > 0 ? lit : dim);
	view->SetPenSize(1.5f);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	for (int32 i = 1; i < 6; i++) {
		view->StrokeLine(BPoint(at.x + points[i - 1].x, at.y + points[i - 1].y),
			BPoint(at.x + points[i].x, at.y + points[i].y));
	}
	view->SetPenSize(1);
	if (status.connected > 0) {
		view->SetHighColor(accent);
		view->FillEllipse(BPoint(at.x + 12, at.y + 1), 2.5f, 2.5f);
	}
}


// Finds the devices nearby. The kit calls back on this looper's thread for each one, and the
// answers go to the panel as messages. It is made once and kept, so that nothing the kit still
// holds is ever freed.
class BluetoothFinder : public Bluetooth::DiscoveryListener {
public:
	BluetoothFinder()
		:
		Bluetooth::DiscoveryListener()
	{
		Run();
	}

	void
	SetTarget(const BMessenger& target)
	{
		fTarget = target;
	}

	virtual void
	DeviceDiscovered(Bluetooth::RemoteDevice* device, Bluetooth::DeviceClass deviceClass)
	{
		BMessage message(kBluetoothMsgFound);
		BString address = bdaddrUtils::ToString(device->GetBluetoothAddress());
		message.AddString("address", address);
		message.AddString("name", device->GetCachedFriendlyName());
		message.AddUInt32("class", deviceClass.Record());
		fTarget.SendMessage(&message);
		Bluetooth::DiscoveryListener::DeviceDiscovered(device, deviceClass);
	}

	virtual void
	InquiryResponse(int discoveryType)
	{
		fTarget.SendMessage(kBluetoothMsgScanned);
		Bluetooth::DiscoveryListener::InquiryResponse(discoveryType);
	}

private:
	BMessenger fTarget;
};


enum BluetoothJob {
	kBluetoothConnect,
	kBluetoothDisconnect,
	kBluetoothRemove
};


// Connecting waits for the device, and for the person at its keyboard, so it runs on its own
// thread.
struct BluetoothJobData {
	BString address;
	BString name;
	BluetoothJob job;
	BMessenger target;
};


int32
BluetoothJobThread(void* pointer)
{
	BluetoothJobData* data = static_cast<BluetoothJobData*>(pointer);
	status_t status = B_ERROR;
#ifdef NOCTURNE_BLUETOOTH_DEMO
	snooze(2500000);
	status = B_OK;
#else
	Bluetooth::LocalDevice* adapter = BluetoothAdapter();
	if (adapter != NULL) {
		BluetoothPeer peer(data->address, adapter);
		switch (data->job) {
			case kBluetoothConnect:
				status = peer.Connect();
				break;
			case kBluetoothDisconnect:
				status = peer.Disconnect(false);
				break;
			case kBluetoothRemove:
				status = peer.Disconnect(true);
				break;
		}
	}
#endif
	BMessage reply(kBluetoothMsgJobDone);
	reply.AddInt32("job", data->job);
	reply.AddInt32("status", status);
	reply.AddString("address", data->address);
	reply.AddString("name", data->name);
	data->target.SendMessage(&reply);
	delete data;
	return 0;
}


// The panel's drawing: the header with the switch, the devices the computer knows, the devices
// nearby or the pairing card, and the settings link. Everything is drawn here, so the panel looks
// like the Network panel and the rest of the top bar.
class BluetoothView : public BView {
public:
	BluetoothView(BRect frame)
		:
		BView(frame, "bluetooth", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
		fPresent(false),
		fVisible(false),
		fScanning(false),
		fPairing(false),
		fSpin(0),
		fHover(-1),
		fBackdrop(NULL)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual ~BluetoothView()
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
	SetContent(bool present, const BString& name, bool visible,
		const std::vector<BluetoothDeviceRow>& known,
		const std::vector<BluetoothDeviceRow>& nearby, bool scanning, bool pairing,
		const BString& pairingName, const BString& status)
	{
		fPresent = present;
		fName = name;
		fVisible = visible;
		fKnown = known;
		fNearby = nearby;
		fScanning = scanning;
		fPairing = pairing;
		fPairingName = pairingName;
		fStatus = status;
		if (fHover >= _RowCount())
			fHover = -1;
		Invalidate();
	}

	void
	Spin()
	{
		fSpin = (fSpin + 40) % 360;
		if (fScanning || fPairing)
			Invalidate();
	}

	float
	PreferredHeight() const
	{
		float height = 74 + 1;
		if (!fPresent)
			return height + 56 + 1 + 44;
		height += 28 + std::max<size_t>(1, _KnownShown()) * kBluetoothRowHeight;
		if (fPairing)
			height += 1 + 28 + 100;
		else
			height += 1 + 28 + std::max<size_t>(1, _NearbyShown()) * kBluetoothRowHeight;
		if (fStatus.Length() > 0)
			height += 22;
		return height + 1 + 44;
	}

	virtual void
	Draw(BRect updateRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color raised = BluetoothBlend(panel, text, 0.08f);
		rgb_color line = BluetoothBlend(panel, text, 0.16f);
		if (fBackdrop != NULL) {
			// over the glass the boxes and lines are the text color, faint
			raised = text;
			raised.alpha = 30;
			line = text;
			line.alpha = 44;
		}
		rgb_color quiet = BluetoothBlend(text, panel, 0.45f);
		rgb_color faint = BluetoothBlend(text, panel, 0.8f);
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

		// the adapter: a tile, its name, and the switch for being visible
		float y = 14;
		SetHighColor(raised);
		FillRoundRect(BRect(14, y, 14 + 40, y + 40), 10, 10);
		BluetoothStatus glyph;
		glyph.connected = 1;
		DrawBluetoothGlyph(this, BPoint(28, y + 11), glyph, accent, faint, accent);
		BFont big(be_bold_font);
		big.SetSize(be_bold_font->Size() * 1.2f);
		SetFont(&big);
		SetHighColor(text);
		DrawString("Bluetooth", BPoint(66, y + 17));
		SetFont(be_plain_font);
		SetHighColor(quiet);
		BString detail;
		if (!fPresent)
			detail = "No Bluetooth adapter found";
		else if (fVisible)
			detail << "Visible as \xe2\x80\x9c" << fName << "\xe2\x80\x9d";
		else
			detail = "Not visible to other devices";
		DrawString(detail.String(), BPoint(66, y + 35));
		if (fPresent)
			_DrawSwitch(_SwitchRect(), fVisible, accent, panel, text, faint);

		float top = 74;
		SetHighColor(line);
		StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
		top += 1;

		if (!fPresent) {
			SetHighColor(quiet);
			DrawString("Plug in a Bluetooth adapter to use this panel.", BPoint(18, top + 32));
			top += 56;
		} else {
			top = _DrawSection("MY DEVICES", false, top, 0, fKnown, _KnownShown(),
				"No devices paired yet", text, quiet, faint, raised, accent, line);

			SetHighColor(line);
			StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
			top += 1;
			if (fPairing)
				top = _DrawPairingCard(top, text, quiet, faint, raised, accent);
			else {
				top = _DrawSection("NEARBY", fScanning, top, static_cast<int32>(_KnownShown()),
					fNearby, _NearbyShown(),
					fScanning ? "Searching\xe2\x80\xa6" : "No devices found", text, quiet, faint,
					raised, accent, line);
			}
			if (fStatus.Length() > 0) {
				SetHighColor(quiet);
				DrawString(fStatus.String(), BPoint(18, top + 15));
				top += 22;
			}
		}

		SetHighColor(line);
		StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
		SetHighColor(accent);
		DrawString("Bluetooth settings" B_UTF8_ELLIPSIS, BPoint(18, top + 27));
		fLinkRect = BRect(0, top + 1, bounds.right, bounds.bottom);
		(void)updateRect;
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
		(void)dragMessage;
	}

	virtual void
	MouseDown(BPoint where)
	{
		if (fPresent && _SwitchRect().InsetByCopy(-6, -6).Contains(where)) {
			Window()->PostMessage(kBluetoothMsgSwitch);
			return;
		}
		if (fPairing && fCancelRect.Contains(where)) {
			Window()->PostMessage(kBluetoothMsgCancel);
			return;
		}
		int32 row = _RowAt(where);
		if (row >= 0) {
			bool known = row < static_cast<int32>(_KnownShown());
			// the word "Forget" at the right edge of a known row
			if (known && where.x >= Bounds().right - 76) {
				BMessage message(kBluetoothMsgForget);
				message.AddInt32("index", row);
				Window()->PostMessage(&message);
				return;
			}
			BMessage message(kBluetoothMsgRow);
			message.AddBool("known", known);
			message.AddInt32("index", known ? row : row - static_cast<int32>(_KnownShown()));
			Window()->PostMessage(&message);
			return;
		}
		if (fLinkRect.Contains(where))
			Window()->PostMessage(kBluetoothMsgSettings);
	}

private:
	size_t
	_KnownShown() const
	{
		return std::min<size_t>(fKnown.size(), kBluetoothMaxKnown);
	}

	size_t
	_NearbyShown() const
	{
		return fPairing ? 0 : std::min<size_t>(fNearby.size(), kBluetoothMaxNearby);
	}

	int32
	_RowCount() const
	{
		return static_cast<int32>(_KnownShown() + _NearbyShown());
	}

	BRect
	_SwitchRect() const
	{
		return BRect(Bounds().right - 14 - 40, 24, Bounds().right - 14, 24 + 22);
	}

	// Where the rows of the known and the nearby devices are. The known ones come first.
	BRect
	_RowFrame(int32 index) const
	{
		float top = 75 + 28;
		size_t known = _KnownShown();
		if (static_cast<size_t>(index) < known)
			return BRect(0, top + index * kBluetoothRowHeight, Bounds().right,
				top + (index + 1) * kBluetoothRowHeight - 1);
		top += std::max<size_t>(1, known) * kBluetoothRowHeight + 1 + 28;
		int32 nearbyIndex = index - static_cast<int32>(known);
		return BRect(0, top + nearbyIndex * kBluetoothRowHeight, Bounds().right,
			top + (nearbyIndex + 1) * kBluetoothRowHeight - 1);
	}

	int32
	_RowAt(BPoint where) const
	{
		if (!fPresent)
			return -1;
		for (int32 i = 0; i < _RowCount(); i++) {
			if (_RowFrame(i).Contains(where))
				return i;
		}
		return -1;
	}

	float
	_DrawSection(const char* title, bool spinning, float top, int32 firstIndex,
		const std::vector<BluetoothDeviceRow>& rows, size_t shown, const char* empty,
		rgb_color text, rgb_color quiet, rgb_color faint, rgb_color raised, rgb_color accent,
		rgb_color line)
	{
		SetHighColor(quiet);
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.85f);
		SetFont(&small);
		DrawString(title, BPoint(18, top + 19));
		SetFont(be_plain_font);
		if (spinning)
			_DrawSpinner(BPoint(Bounds().right - 24, top + 14), accent, faint);
		top += 28;

		if (shown == 0) {
			SetHighColor(quiet);
			DrawString(empty, BPoint(18, top + 26));
			return top + kBluetoothRowHeight;
		}
		for (size_t i = 0; i < shown; i++) {
			BRect row(0, top, Bounds().right, top + kBluetoothRowHeight - 1);
			const BluetoothDeviceRow& item = rows[i];
			bool hover = fHover == firstIndex + static_cast<int32>(i);
			if (hover || item.connected) {
				SetHighColor(raised);
				FillRoundRect(row.InsetByCopy(6, 2), 8, 8);
			}
			_DrawDeviceTile(BRect(row.left + 14, row.top + 5, row.left + 48, row.top + 39),
				item.deviceClass, item.connected ? accent : quiet, item.connected ? accent : faint);
			BFont bold(be_bold_font);
			SetFont(&bold);
			SetHighColor(text);
			DrawString(item.name.String(), BPoint(row.left + 60, row.top + 19));
			SetFont(be_plain_font);
			SetHighColor(quiet);
			const char* state = !item.known ? "Click to pair"
				: (item.connected ? "Connected" : "Not connected");
			DrawString(state, BPoint(row.left + 60, row.top + 35));
			if (item.known && hover) {
				SetHighColor(quiet);
				DrawString("Forget", BPoint(row.right - 56, row.top + 27));
			}
			top = row.bottom + 1;
		}
		(void)line;
		return top;
	}

	// The card of option D: who is being paired, a spinner, what to do, and Cancel.
	float
	_DrawPairingCard(float top, rgb_color text, rgb_color quiet, rgb_color faint,
		rgb_color raised, rgb_color accent)
	{
		SetHighColor(quiet);
		BFont small(be_plain_font);
		small.SetSize(be_plain_font->Size() * 0.85f);
		SetFont(&small);
		BString title("PAIRING WITH ");
		title << fPairingName;
		title.ToUpper();
		DrawString(title.String(), BPoint(18, top + 19));
		SetFont(be_plain_font);
		_DrawSpinner(BPoint(Bounds().right - 24, top + 14), accent, faint);
		top += 28;

		SetHighColor(raised);
		FillRoundRect(BRect(14, top, Bounds().right - 14, top + 88), 10, 10);
		BFont big(be_plain_font);
		big.SetSize(be_plain_font->Size() * 1.1f);
		SetFont(&big);
		SetHighColor(text);
		DrawString("Waiting for the device", BPoint(28, top + 26));
		SetFont(be_plain_font);
		SetHighColor(quiet);
		DrawString("If it asks for a PIN, Haiku opens a window for it.", BPoint(28, top + 46));
		fCancelRect = BRect(Bounds().right - 14 - 90, top + 54, Bounds().right - 24, top + 78);
		rgb_color button = BluetoothBlend(raised, text, 0.12f);
		if (fBackdrop != NULL)
			button = make_color(text.red, text.green, text.blue, 56);
		SetHighColor(button);
		FillRoundRect(fCancelRect, 6, 6);
		SetHighColor(text);
		DrawString("Cancel", BPoint(fCancelRect.left + 22, fCancelRect.top + 17));
		return top + 100;
	}

	void
	_DrawSpinner(BPoint center, rgb_color accent, rgb_color faint)
	{
		SetPenSize(2);
		SetHighColor(faint);
		StrokeEllipse(center, 6, 6);
		SetHighColor(accent);
		StrokeArc(center, 6, 6, fSpin, 90);
		SetPenSize(1);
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

	// A small picture of the sort of device in a dark tile.
	void
	_DrawDeviceTile(BRect tile, uint32 deviceClass, rgb_color color, rgb_color tileColor)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		SetHighColor(BluetoothBlend(panel, ui_color(B_PANEL_TEXT_COLOR), 0.03f));
		FillRoundRect(tile, 9, 9);
		BPoint center((tile.left + tile.right) / 2, (tile.top + tile.bottom) / 2);
		SetHighColor(color);
		SetPenSize(1.6f);
		uint32 kind = BluetoothKind(deviceClass);
		if (kind == kBluetoothAudio) {
			StrokeArc(BPoint(center.x, center.y + 1), 7, 7, 0, 180);
			FillRoundRect(BRect(center.x - 9, center.y, center.x - 5, center.y + 7), 1.5f, 1.5f);
			FillRoundRect(BRect(center.x + 5, center.y, center.x + 9, center.y + 7), 1.5f, 1.5f);
		} else if (kind == (0x100 | 1) || kind == (0x100 | 3)) {
			StrokeRoundRect(BRect(center.x - 9, center.y - 5, center.x + 9, center.y + 5), 2, 2);
			for (int32 i = 0; i < 4; i++)
				FillRect(BRect(center.x - 6 + i * 4, center.y - 2, center.x - 5 + i * 4,
					center.y - 1));
			StrokeLine(BPoint(center.x - 4, center.y + 2), BPoint(center.x + 4, center.y + 2));
		} else if (kind == (0x100 | 2)) {
			StrokeRoundRect(BRect(center.x - 5, center.y - 8, center.x + 5, center.y + 8), 5, 5);
			StrokeLine(BPoint(center.x, center.y - 8), BPoint(center.x, center.y - 1));
		} else if (kind == kBluetoothPhone) {
			StrokeRoundRect(BRect(center.x - 5, center.y - 8, center.x + 5, center.y + 8), 2, 2);
			FillEllipse(BPoint(center.x, center.y + 5), 1, 1);
		} else if (kind == kBluetoothComputer) {
			StrokeRoundRect(BRect(center.x - 9, center.y - 7, center.x + 9, center.y + 3), 1.5f,
				1.5f);
			StrokeLine(BPoint(center.x - 6, center.y + 7), BPoint(center.x + 6, center.y + 7));
		} else {
			BluetoothStatus glyph;
			glyph.connected = 0;
			DrawBluetoothGlyph(this, BPoint(center.x - 6, center.y - 8), glyph, color, color,
				color);
		}
		SetPenSize(1);
		(void)tileColor;
	}

	BString fName;
	BString fPairingName;
	BString fStatus;
	bool fPresent;
	bool fVisible;
	bool fScanning;
	bool fPairing;
	int32 fSpin;
	std::vector<BluetoothDeviceRow> fKnown;
	std::vector<BluetoothDeviceRow> fNearby;
	int32 fHover;
	BRect fLinkRect;
	BBitmap* fBackdrop;
	BRect fCancelRect;
};


class BluetoothPopover : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "BluetoothPopover")
	BluetoothPopover(BPoint screenPoint)
		:
		BWindow(BRect(screenPoint.x, screenPoint.y, screenPoint.x + kBluetoothWidth,
				screenPoint.y + 200),
			"Bluetooth", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
		fRunner(NULL),
		fAnchor(screenPoint),
		fPresent(false),
		fVisible(false),
		fScanning(false),
		fPairing(false),
		fTicks(0)
	{
		fView = new BluetoothView(Bounds());
		AddChild(fView);
		fPresent = _HasAdapter();
		_ReadVisible();
		_Refresh();
		_StartScan();
		// the panel is not shown yet, so the screen behind it can be copied now
		fView->SetBackdrop(CaptureGlassBackdrop(Frame(), kBluetoothWidth));
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kBluetoothMsgTick), 250000);
	}

	~BluetoothPopover()
	{
		delete fRunner;
		_Finder()->SetTarget(BMessenger());
	}

	// The panel closes when it loses the focus, but not while a device is being paired: the
	// window Haiku opens for the PIN takes the focus.
	virtual void
	WindowActivated(bool active)
	{
		if (!active && !fPairing)
			PostMessage(B_QUIT_REQUESTED);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kBluetoothMsgTick:
				fView->Spin();
				fTicks++;
				// the lists are read once a second and a half, the search is renewed when it ends
				if (fTicks % 6 == 0) {
					_Refresh();
					if (!fScanning && !fPairing && fTicks % 48 == 0)
						_StartScan();
				}
				break;

			case kBluetoothMsgSwitch:
				_ToggleVisible();
				break;

			case kBluetoothMsgRow:
			{
				int32 index;
				bool known;
				if (message->FindInt32("index", &index) == B_OK
					&& message->FindBool("known", &known) == B_OK)
					_Choose(known, index);
				break;
			}

			case kBluetoothMsgForget:
			{
				int32 index;
				if (message->FindInt32("index", &index) == B_OK && index >= 0
					&& index < static_cast<int32>(fKnown.size()))
					_Start(kBluetoothRemove, fKnown[index]);
				break;
			}

			case kBluetoothMsgFound:
				_Found(message);
				break;

			case kBluetoothMsgScanned:
				fScanning = false;
				_Refresh();
				break;

			case kBluetoothMsgCancel:
				_Cancel();
				break;

			case kBluetoothMsgJobDone:
				_Done(message);
				break;

			case kBluetoothMsgSettings:
				_OpenSettings();
				PostMessage(B_QUIT_REQUESTED);
				break;

			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	static BluetoothFinder*
	_Finder()
	{
		static BluetoothFinder* sFinder = new BluetoothFinder();
		return sFinder;
	}

	bool
	_HasAdapter() const
	{
#ifdef NOCTURNE_BLUETOOTH_DEMO
		return BluetoothPresent();
#else
		return BluetoothAdapter() != NULL;
#endif
	}

	void
	_ReadVisible()
	{
#ifdef NOCTURNE_BLUETOOTH_DEMO
		fVisible = true;
		fName = "haiku-pc";
#else
		Bluetooth::LocalDevice* adapter = BluetoothAdapter();
		if (adapter == NULL)
			return;
		int mode = adapter->GetDiscoverable();
		fVisible = mode == Bluetooth::DiscoveryAgent::GIAC
			|| mode == Bluetooth::DiscoveryAgent::LIAC;
		fName = adapter->GetFriendlyName();
#endif
	}

	void
	_ToggleVisible()
	{
		fVisible = !fVisible;
#ifndef NOCTURNE_BLUETOOTH_DEMO
		Bluetooth::LocalDevice* adapter = BluetoothAdapter();
		if (adapter != NULL) {
			status_t status = adapter->SetDiscoverable(fVisible
				? Bluetooth::DiscoveryAgent::GIAC : Bluetooth::DiscoveryAgent::NOT_DISCOVERABLE);
			if (status != B_OK) {
				fVisible = !fVisible;
				fStatus = "Could not change the visibility";
			}
		}
#endif
		_Refresh();
	}

	void
	_StartScan()
	{
		if (!fPresent || fScanning)
			return;
#ifdef NOCTURNE_BLUETOOTH_DEMO
		fScanning = true;
		fNearby.clear();
		BluetoothReadNearby(fNearby);
		PostMessage(kBluetoothMsgScanned);
#else
		Bluetooth::LocalDevice* adapter = BluetoothAdapter();
		if (adapter == NULL)
			return;
		_Finder()->SetTarget(BMessenger(this));
		Bluetooth::DiscoveryAgent* agent = adapter->GetDiscoveryAgent();
		if (agent != NULL
			&& agent->StartInquiry(Bluetooth::DiscoveryAgent::GIAC, _Finder()) == B_OK)
			fScanning = true;
#endif
	}

	// A device the search found: it is shown unless it is one the computer knows already.
	void
	_Found(BMessage* message)
	{
		BluetoothDeviceRow row;
		if (message->FindString("address", &row.address) != B_OK)
			return;
		BString name;
		message->FindString("name", &name);
		row.name = BluetoothName(name, row.address);
		row.deviceClass = message->GetUInt32("class", 0);
		row.known = false;
		row.connected = false;
		for (size_t i = 0; i < fKnown.size(); i++) {
			if (fKnown[i].address == row.address)
				return;
		}
		for (size_t i = 0; i < fNearby.size(); i++) {
			if (fNearby[i].address == row.address) {
				fNearby[i] = row;
				_Refresh();
				return;
			}
		}
		fNearby.push_back(row);
		_Refresh();
	}

	void
	_Choose(bool known, int32 index)
	{
		if (fPairing)
			return;
		const std::vector<BluetoothDeviceRow>& rows = known ? fKnown : fNearby;
		if (index < 0 || index >= static_cast<int32>(rows.size()))
			return;
		const BluetoothDeviceRow& row = rows[index];
		_Start(row.connected ? kBluetoothDisconnect : kBluetoothConnect, row);
	}

	void
	_Start(BluetoothJob job, const BluetoothDeviceRow& row)
	{
		if (fPairing)
			return;
		BluetoothJobData* data = new BluetoothJobData();
		data->address = row.address;
		data->name = row.name;
		data->job = job;
		data->target = BMessenger(this);
		thread_id thread = spawn_thread(BluetoothJobThread, "bluetooth job", B_NORMAL_PRIORITY,
			data);
		if (thread < 0) {
			delete data;
			fStatus = "Could not start";
			_Refresh();
			return;
		}
		fPairing = true;
		fPairingName = row.name;
		fPairingAddress = row.address;
		fStatus = "";
		resume_thread(thread);
		_Refresh();
	}

	void
	_Cancel()
	{
#ifndef NOCTURNE_BLUETOOTH_DEMO
		Bluetooth::LocalDevice* adapter = BluetoothAdapter();
		if (adapter != NULL && fPairingAddress.Length() > 0) {
			BluetoothPeer peer(fPairingAddress, adapter);
			peer.CancelConnection();
		}
#endif
		fStatus = "Cancelled";
	}

	void
	_Done(BMessage* message)
	{
		int32 job = message->GetInt32("job", 0);
		status_t status = message->GetInt32("status", B_ERROR);
		BString name = message->GetString("name", "the device");
		fPairing = false;
		if (status == B_OK) {
			fStatus = "";
			if (job == kBluetoothRemove)
				fStatus << "Forgot " << name;
			// a device that has just paired is no longer "nearby"
			BString address = message->GetString("address", "");
			for (size_t i = 0; i < fNearby.size(); i++) {
				if (fNearby[i].address == address) {
					fNearby.erase(fNearby.begin() + i);
					break;
				}
			}
		} else if (fStatus != "Cancelled") {
			fStatus = "Could not ";
			fStatus << (job == kBluetoothDisconnect ? "disconnect " : "connect to ") << name;
		}
		_Refresh();
		if (!fScanning)
			_StartScan();
	}

	void
	_Refresh()
	{
		fPresent = _HasAdapter();
		fKnown.clear();
		BluetoothReadKnownDevices(fKnown);
		// a device found before it was paired moves up to "My devices"
		for (size_t i = 0; i < fNearby.size();) {
			bool known = false;
			for (size_t j = 0; j < fKnown.size(); j++)
				known = known || fKnown[j].address == fNearby[i].address;
			if (known)
				fNearby.erase(fNearby.begin() + i);
			else
				i++;
		}
		fView->SetContent(fPresent, fName, fVisible, fKnown, fNearby, fScanning, fPairing,
			fPairingName, fStatus);
		_Fit();
	}

	// Sizes the window to the content and keeps it on the screen.
	void
	_Fit()
	{
		BRect screen = BScreen(this).Frame();
		float x = std::min(fAnchor.x, screen.right - kBluetoothWidth - 8);
		MoveTo(std::max(x, screen.left + 8), fAnchor.y);
		ResizeTo(kBluetoothWidth, fView->PreferredHeight());
	}

	void
	_OpenSettings()
	{
		BPath path;
		if (find_directory(B_SYSTEM_PREFERENCES_DIRECTORY, &path) != B_OK)
			return;
		path.Append("Bluetooth");
		entry_ref ref;
		if (get_ref_for_path(path.Path(), &ref) == B_OK)
			be_roster->Launch(&ref);
	}

	BMessageRunner* fRunner;
	BluetoothView* fView;
	BPoint fAnchor;
	BString fName;
	BString fStatus;
	BString fPairingName;
	BString fPairingAddress;
	bool fPresent;
	bool fVisible;
	bool fScanning;
	bool fPairing;
	int32 fTicks;
	std::vector<BluetoothDeviceRow> fKnown;
	std::vector<BluetoothDeviceRow> fNearby;
};


}	// namespace


#endif	// BLUETOOTH_POPOVER_H
