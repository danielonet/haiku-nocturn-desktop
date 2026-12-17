/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Network: the panel behind the network widget in the top bar. The Overview page lists
// every network interface the way "netplan status" does: state, addresses, gateway, DNS and
// traffic, one card each. Name & DNS and Services show what Haiku's Network preferences
// configure. Editing still goes through Haiku's own Network preferences, which a button opens.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <vector>

#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <unistd.h>

#include <Alert.h>
#include <Application.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <ListItem.h>
#include <ListView.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Messenger.h>
#include <PopUpMenu.h>
#include <RadioButton.h>
#include <MessageRunner.h>
#include <NetworkAddress.h>
#include <NetworkDevice.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <NetworkRoute.h>
#include <Path.h>
#include <Roster.h>
#include <ScrollBar.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "NocturneLog.h"


static const char* kSignature = "application/x-vnd.Nocturne-Network";
static const bigtime_t kInterval = 2000000;
static const uint32 kMsgTick = 'tick';
static const uint32 kMsgPage = 'page';
static const uint32 kMsgApplyHosts = 'aphs';
static const uint32 kMsgConfigure = 'conf';
static const uint32 kMsgApplyNames = 'apnm';
static const uint32 kMsgToggleService = 'tgsv';
static const uint32 kMsgApplyInterface = 'apif';
static const uint32 kMsgModeChanged = 'mode';
static const uint32 kMsgPickInterface = 'pick';
static const uint32 kMsgWifiWindow = 'wfwn';
static const uint32 kMsgWifiShow = 'wfsh';
static const uint32 kMsgWifiClosed = 'wfcl';
static const uint32 kMsgWifiScan = 'wfsc';
static const uint32 kMsgWifiPick = 'wfpk';
static const uint32 kMsgWifiJoin = 'wfjn';
static const uint32 kMsgWifiLeave = 'wflv';

// net_server's signature and the message that rewrites resolv.conf, keeping the DNS servers that
// DHCP supplied
static const char* kNetServerSignature = "application/x-vnd.haiku-net_server";
static const uint32 kMsgConfigureResolver = 'COrs';

static const rgb_color kUpColor = {70, 190, 120, 255};
static const rgb_color kDownColor = {200, 90, 80, 255};
static const rgb_color kIdleColor = {140, 140, 150, 255};


static BString
FormatBytes(double bytes)
{
	static const char* const kUnits[] = {"B", "KiB", "MiB", "GiB", "TiB"};
	int32 unit = 0;
	while (bytes >= 1024 && unit < 4) {
		bytes /= 1024;
		unit++;
	}
	char buffer[32];
	snprintf(buffer, sizeof(buffer), unit == 0 ? "%.0f %s" : "%.1f %s", bytes, kUnits[unit]);
	return BString(buffer);
}


static rgb_color
CardColor()
{
	// a little lighter than the window; tint_color() jumps too far on a dark window
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	float amount = panel.IsLight() ? 0.6f : 0.06f;
	rgb_color card;
	card.red = static_cast<uint8>(panel.red + (255 - panel.red) * amount);
	card.green = static_cast<uint8>(panel.green + (255 - panel.green) * amount);
	card.blue = static_cast<uint8>(panel.blue + (255 - panel.blue) * amount);
	card.alpha = 255;
	return card;
}


// One card: a title with a status dot, a subtitle and rows of label and value.
struct Card {
	BString title;
	BString subtitle;
	rgb_color status;
	std::vector<BString> labels;
	std::vector<BString> values;

	void
	Add(const char* label, const BString& value)
	{
		if (value.Length() == 0)
			return;
		labels.push_back(BString(label));
		values.push_back(value);
	}
};


// Cards stacked in a scrolling column.
class CardListView : public BView {
public:
	CardListView(const char* name)
		:
		BView(name, B_WILL_DRAW | B_FRAME_EVENTS | B_FULL_UPDATE_ON_RESIZE),
		fHeight(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(300, 100));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	void
	SetCards(const std::vector<Card>& cards)
	{
		fCards = cards;
		fHeight = 0;
		for (size_t i = 0; i < fCards.size(); i++)
			fHeight += _CardHeight(fCards[i]) + kGap;
		_UpdateScrollBar();
		Invalidate();
	}

	virtual void
	AttachedToWindow()
	{
		_UpdateScrollBar();
	}

	virtual void
	FrameResized(float, float)
	{
		_UpdateScrollBar();
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(bounds);
		font_height height;
		be_plain_font->GetHeight(&height);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);

		float y = 0;
		for (size_t i = 0; i < fCards.size(); i++) {
			const Card& card = fCards[i];
			float cardHeight = _CardHeight(card);
			BRect rect(1, y + 1, bounds.right - 1, y + cardHeight - 1);
			SetHighColor(CardColor());
			FillRoundRect(rect, 8, 8);
			SetHighColor(tint_color(CardColor(), B_DARKEN_2_TINT));
			StrokeRoundRect(rect, 8, 8);

			SetHighColor(card.status);
			FillEllipse(BPoint(rect.left + 20, rect.top + 22), 5, 5);
			SetHighColor(text);
			SetFont(be_bold_font);
			DrawString(card.title.String(), BPoint(rect.left + 34, rect.top + 18 + height.ascent / 2));
			SetFont(be_plain_font);
			SetHighColor(dim);
			DrawString(card.subtitle.String(),
				BPoint(rect.right - 14 - StringWidth(card.subtitle.String()),
					rect.top + 18 + height.ascent / 2));

			float rowTop = rect.top + 40;
			for (size_t row = 0; row < card.labels.size(); row++) {
				float baseline = rowTop + row * kRow + height.ascent;
				SetHighColor(dim);
				DrawString(card.labels[row].String(), BPoint(rect.left + 34, baseline));
				SetHighColor(text);
				BString value = card.values[row];
				TruncateString(&value, B_TRUNCATE_MIDDLE, rect.Width() - 160 - 14);
				DrawString(value.String(), BPoint(rect.left + 160, baseline));
			}
			y += cardHeight + kGap;
		}
		if (fCards.empty()) {
			SetHighColor(dim);
			DrawString("Nothing to show.", BPoint(12, 24));
		}
	}

private:
	static const int32 kGap = 12;
	static const int32 kRow = 22;

	float
	_CardHeight(const Card& card) const
	{
		return 40 + card.labels.size() * kRow + 12;
	}

	void
	_UpdateScrollBar()
	{
		BScrollBar* bar = ScrollBar(B_VERTICAL);
		if (bar == NULL)
			return;
		float range = std::max(0.0f, fHeight - Bounds().Height());
		bar->SetRange(0, range);
		bar->SetProportion(fHeight > 0 ? std::min(1.0f, Bounds().Height() / fHeight) : 1);
		bar->SetSteps(kRow, Bounds().Height() - kRow);
	}

	std::vector<Card> fCards;
	float fHeight;
};


static BString
ReadWholeFile(const char* path)
{
	BString content;
	BFile file(path, B_READ_ONLY);
	if (file.InitCheck() != B_OK)
		return content;
	off_t size = 0;
	file.GetSize(&size);
	if (size <= 0 || size > 1024 * 1024)
		return content;
	char* buffer = content.LockBuffer(size);
	ssize_t read = file.Read(buffer, size);
	content.UnlockBuffer(read > 0 ? read : 0);
	return content;
}


static BString
TrimmedFirstLine(const BString& text)
{
	BString line = text;
	int32 end = line.FindFirst('\n');
	if (end >= 0)
		line.Truncate(end);
	line.Trim();
	return line;
}


// The name servers and search domain from Haiku's resolv.conf.
static void
ReadDnsServers(std::vector<BString>& servers, BString& domain)
{
	BString content = ReadWholeFile("/boot/system/settings/network/resolv.conf");
	int32 start = 0;
	while (start < content.Length()) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;
		if (line.StartsWith("nameserver")) {
			line.Remove(0, 10);
			line.Trim();
			if (line.Length() > 0)
				servers.push_back(line);
		} else if (line.StartsWith("domain") || line.StartsWith("search")) {
			line.Remove(0, 6);
			line.Trim();
			if (domain.Length() == 0)
				domain = line;
		}
	}
}



// Haiku keeps its network settings in the system settings folder, and net_server watches the
// files there: writing them is how changes are applied.
static BString
SettingsFile(const char* leaf)
{
	BPath path;
	find_directory(B_SYSTEM_SETTINGS_DIRECTORY, &path, true);
	path.Append("network");
	create_directory(path.Path(), 0755);
	path.Append(leaf);
	return BString(path.Path());
}


static status_t
WriteWholeFile(const char* path, const BString& text)
{
	BFile file(path, B_WRITE_ONLY | B_CREATE_FILE | B_ERASE_FILE);
	status_t status = file.InitCheck();
	if (status != B_OK)
		return status;
	ssize_t written = file.Write(text.String(), text.Length());
	return written == text.Length() ? B_OK : B_ERROR;
}


static void
SplitLines(const BString& text, std::vector<BString>& lines)
{
	int32 start = 0;
	while (start < text.Length()) {
		int32 end = text.FindFirst('\n', start);
		if (end < 0)
			end = text.Length();
		BString line;
		text.CopyInto(line, start, end - start);
		lines.push_back(line);
		start = end + 1;
	}
}


static BString
JoinLines(const std::vector<BString>& lines)
{
	BString text;
	for (size_t i = 0; i < lines.size(); i++)
		text << lines[i] << "\n";
	return text;
}


static BString
Trimmed(const BString& text)
{
	BString copy = text;
	copy.Trim();
	return copy;
}


static int32
CountChar(const BString& text, char c)
{
	int32 count = 0;
	for (int32 i = 0; i < text.Length(); i++)
		if (text.ByteAt(i) == c)
			count++;
	return count;
}


// An IPv4 address in dotted form, or an empty string for anything else.
static bool
IsIPv4(const BString& text)
{
	in_addr address;
	return text.Length() > 0 && inet_pton(AF_INET, text.String(), &address) == 1;
}


// "24" or "255.255.255.0": the mask in dotted form.
static BString
MaskFromText(const BString& text)
{
	if (IsIPv4(text))
		return text;
	int32 prefix = atoi(text.String());
	if (text.Length() == 0 || prefix < 0 || prefix > 32)
		return BString();
	uint32 mask = prefix == 0 ? 0 : (0xffffffffU << (32 - prefix));
	char buffer[32];
	snprintf(buffer, sizeof(buffer), "%u.%u.%u.%u", (mask >> 24) & 255, (mask >> 16) & 255,
		(mask >> 8) & 255, mask & 255);
	return BString(buffer);
}


struct InterfaceConfig {
	bool automatic;
	BString address;
	BString mask;
	BString gateway;
	// the interface is switched off in the file
	bool disabled;
	// 0 keeps the driver's size
	int32 mtu;
	bool ipv6;

	InterfaceConfig()
		:
		automatic(true),
		disabled(false),
		mtu(0),
		ipv6(true)
	{
	}
};


// Finds the "interface DEVICE { ... }" block in the lines; first and last are line indexes.
static bool
FindInterfaceBlock(const std::vector<BString>& lines, const BString& device, size_t& first,
	size_t& last)
{
	for (size_t i = 0; i < lines.size(); i++) {
		BString line = Trimmed(lines[i]);
		if (!line.StartsWith("interface "))
			continue;
		line.Remove(0, 10);
		int32 brace = line.FindFirst('{');
		if (brace >= 0)
			line.Truncate(brace);
		line.Trim();
		line.RemoveAll("\"");
		if (line != device)
			continue;
		int32 depth = 0;
		for (size_t j = i; j < lines.size(); j++) {
			depth += CountChar(lines[j], '{') - CountChar(lines[j], '}');
			if (depth <= 0 && j >= i) {
				first = i;
				last = j;
				return true;
			}
		}
	}
	return false;
}


static InterfaceConfig
LoadInterfaceConfig(const BString& device)
{
	InterfaceConfig config;
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(SettingsFile("interfaces").String()), lines);
	size_t first, last;
	if (!FindInterfaceBlock(lines, device, first, last))
		return config;
	bool inet = false;
	bool sawIpv6 = false;
	for (size_t i = first; i <= last; i++) {
		BString line = Trimmed(lines[i]);
		if (line.StartsWith("family")) {
			inet = line.FindFirst("inet6") < 0;
			sawIpv6 |= !inet;
			continue;
		}
		if (line.StartsWith("disabled") && line.FindFirst("false") < 0) {
			config.disabled = true;
			continue;
		}
		if (line.StartsWith("mtu")) {
			config.mtu = atoi(line.String() + 3);
			continue;
		}
		if (!inet)
			continue;
		BString value;
		int32 space = line.FindFirst(' ');
		if (space < 0)
			space = line.FindFirst('\t');
		if (space > 0) {
			line.CopyInto(value, space, line.Length() - space);
			value.Trim();
			line.Truncate(space);
		}
		if (line == "auto_config")
			config.automatic = value != "false";
		else if (line == "address") {
			config.address = value;
			config.automatic = false;
		} else if (line == "mask")
			config.mask = value;
		else if (line == "gateway")
			config.gateway = value;
	}
	config.ipv6 = sawIpv6;
	return config;
}


static BString
InterfaceBlockText(const BString& device, const InterfaceConfig& config)
{
	BString text;
	text << "interface " << device << " {\n";
	if (config.disabled)
		text << "\tdisabled true\n";
	if (config.mtu > 0)
		text << "\tmtu " << config.mtu << "\n";
	text << "\taddress {\n\t\tfamily inet\n";
	if (config.automatic)
		text << "\t\tauto_config true\n";
	else {
		text << "\t\taddress " << config.address << "\n";
		text << "\t\tmask " << config.mask << "\n";
		if (config.gateway.Length() > 0)
			text << "\t\tgateway " << config.gateway << "\n";
	}
	text << "\t}\n";
	if (config.ipv6)
		text << "\taddress {\n\t\tfamily inet6\n\t\tauto_config true\n\t}\n";
	text << "}\n";
	return text;
}


// Replaces the device's block in the interfaces file, or adds one.
static status_t
SaveInterfaceConfig(const BString& device, const InterfaceConfig& config)
{
	BString path = SettingsFile("interfaces");
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(path.String()), lines);
	size_t first, last;
	if (FindInterfaceBlock(lines, device, first, last))
		lines.erase(lines.begin() + first, lines.begin() + last + 1);
	if (!lines.empty() && Trimmed(lines.back()).Length() > 0)
		lines.push_back(BString());
	BString text = JoinLines(lines);
	text << InterfaceBlockText(device, config);
	return WriteWholeFile(path.String(), text);
}


static status_t
SaveHostName(const BString& name)
{
	BString text(name);
	text << "\n";
	status_t status = WriteWholeFile(SettingsFile("hostname").String(), text);
	if (status == B_OK)
		sethostname(name.String(), name.Length());
	return status;
}


static status_t
SaveDns(const std::vector<BString>& servers, const BString& domain)
{
	BMessage message(kMsgConfigureResolver);
	for (size_t i = 0; i < servers.size(); i++)
		message.AddString("nameserver", servers[i]);
	if (domain.Length() > 0)
		message.AddString("domain", domain);
	BMessenger server(kNetServerSignature);
	if (!server.IsValid())
		return B_NAME_NOT_FOUND;
	BMessage reply;
	status_t status = server.SendMessage(&message, &reply, 3000000, 3000000);
	if (status != B_OK)
		return status;
	int32 result = B_OK;
	reply.FindInt32("status", &result);
	return result;
}


static std::vector<Card>
BuildInterfaceCards()
{
	std::vector<Card> cards;
	std::vector<BString> servers;
	BString searchDomain;
	ReadDnsServers(servers, searchDomain);
	BString dns;
	for (size_t i = 0; i < servers.size(); i++) {
		if (i > 0)
			dns << ", ";
		dns << servers[i];
	}

	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		Card card;
		bool loopback = (interface.Flags() & IFF_LOOPBACK) != 0;
		bool up = (interface.Flags() & IFF_UP) != 0;
		bool link = interface.HasLink();
		BNetworkDevice device(interface.Name());
		bool wireless = device.IsWireless();

		card.title = interface.Name();
		int32 slash = card.title.FindLast('/');
		if (slash >= 0 && !loopback) {
			// "/dev/net/ipro1000/0" reads better as "ipro1000/0"
			BString shortName;
			card.title.CopyInto(shortName, 9, card.title.Length() - 9);
			if (card.title.StartsWith("/dev/net/"))
				card.title = shortName;
		}
		card.subtitle = loopback ? "Loopback" : (wireless ? "Wi-Fi" : "Ethernet");
		card.status = !up ? kIdleColor : ((link || loopback) ? kUpColor : kDownColor);

		BString state = !up ? "Down" : ((link || loopback) ? "Up" : "No link");
		card.Add("State", state);

		if (wireless) {
			uint32 networkCookie = 0;
			wireless_network network;
			if (device.GetNextAssociatedNetwork(networkCookie, network) == B_OK) {
				BString line = network.name;
				line << ", signal " << static_cast<int32>(network.signal_strength) << " %";
				card.Add("Wi-Fi network", line);
			}
		}

		BString addresses;
		for (int32 i = 0; i < interface.CountAddresses(); i++) {
			BNetworkInterfaceAddress address;
			if (interface.GetAddressAt(i, address) != B_OK)
				continue;
			BString text = address.Address().ToString(false);
			if (text.Length() == 0 || text == "0.0.0.0" || text == "::")
				continue;
			ssize_t prefix = address.Mask().PrefixLength();
			if (prefix > 0)
				text << "/" << static_cast<int32>(prefix);
			if (addresses.Length() > 0)
				addresses << ", ";
			addresses << text;
		}
		card.Add("Addresses", addresses);

		sockaddr gateway;
		if (BNetworkRoute::GetDefaultGateway(AF_INET, interface.Name(), gateway) == B_OK) {
			BNetworkAddress gatewayAddress(gateway);
			BString text = gatewayAddress.ToString(false);
			if (text.Length() > 0 && text != "0.0.0.0")
				card.Add("Gateway", text);
		}
		if (!loopback && up)
			card.Add("DNS", dns);

		BNetworkAddress hardware;
		if (!loopback && interface.GetHardwareAddress(hardware) == B_OK)
			card.Add("MAC address", hardware.ToString(false));
		BString mtu;
		mtu << static_cast<int32>(interface.MTU());
		card.Add("MTU", mtu);

		ifreq_stats stats;
		if (interface.GetStats(stats) == B_OK) {
			BString traffic;
			traffic << FormatBytes(static_cast<double>(stats.receive.bytes)) << " received, "
				<< FormatBytes(static_cast<double>(stats.send.bytes)) << " sent";
			card.Add("Traffic", traffic);
			if (stats.receive.errors > 0 || stats.send.errors > 0) {
				BString errors;
				errors << stats.receive.errors << " receive, " << stats.send.errors << " send";
				card.Add("Errors", errors);
			}
		}
		cards.push_back(card);
	}
	// physical interfaces first, the loopback last
	std::stable_sort(cards.begin(), cards.end(), [](const Card& a, const Card& b) {
		return (a.subtitle != "Loopback") && (b.subtitle == "Loopback");
	});
	return cards;
}


static std::vector<Card>
BuildNameCards()
{
	std::vector<Card> cards;
	Card names;
	names.title = "Name and DNS";
	names.subtitle = "/boot/system/settings/network";
	names.status = kUpColor;
	names.Add("Host name", TrimmedFirstLine(ReadWholeFile("/boot/system/settings/network/hostname")));
	std::vector<BString> servers;
	BString domain;
	ReadDnsServers(servers, domain);
	for (size_t i = 0; i < servers.size(); i++)
		names.Add(i == 0 ? "DNS servers" : "", servers[i]);
	names.Add("Search domain", domain);
	if (names.labels.empty())
		names.Add("Host name", BString("not set"));
	cards.push_back(names);

	Card hosts;
	hosts.title = "Hosts file";
	hosts.subtitle = "/boot/system/settings/network/hosts";
	hosts.status = kIdleColor;
	BString content = ReadWholeFile("/boot/system/settings/network/hosts");
	int32 start = 0;
	while (start < content.Length() && hosts.labels.size() < 12) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;
		if (line.Length() == 0 || line.ByteAt(0) == '#')
			continue;
		int32 split = line.FindFirst(' ');
		if (split < 0)
			split = line.FindFirst('\t');
		if (split < 0)
			continue;
		BString address;
		BString name;
		line.CopyInto(address, 0, split);
		line.CopyInto(name, split, line.Length() - split);
		name.Trim();
		hosts.Add(address.String(), name);
	}
	if (hosts.labels.empty())
		hosts.Add("Entries", BString("none"));
	cards.push_back(hosts);
	return cards;
}


// True when a team runs a program whose name is the command's program name.
static bool
IsProgramRunning(const BString& command)
{
	BString program = command;
	int32 space = program.FindFirst(' ');
	if (space > 0)
		program.Truncate(space);
	int32 slash = program.FindLast('/');
	if (slash >= 0)
		program.Remove(0, slash + 1);
	if (program.Length() == 0)
		return false;
	int32 cookie = 0;
	team_info team;
	while (get_next_team_info(&cookie, &team) == B_OK) {
		BString arguments(team.args);
		int32 firstSpace = arguments.FindFirst(' ');
		if (firstSpace > 0)
			arguments.Truncate(firstSpace);
		int32 lastSlash = arguments.FindLast('/');
		if (lastSlash >= 0)
			arguments.Remove(0, lastSlash + 1);
		if (arguments == program)
			return true;
	}
	return false;
}


struct ServiceInfo {
	BString name;
	BString command;
	bool enabled;
	size_t first;
	size_t last;
	bool commented;
};


// Reads the "service NAME { launch COMMAND }" blocks. A block is switched off when its lines are
// commented out, as Haiku's own file ships telnet and ftp, or when it has "disabled true".
static void
ParseServices(const std::vector<BString>& lines, std::vector<ServiceInfo>& services)
{
	ServiceInfo service;
	bool inBlock = false;
	for (size_t i = 0; i < lines.size(); i++) {
		BString line = Trimmed(lines[i]);
		bool commented = line.ByteAt(0) == '#';
		if (commented) {
			line.Remove(0, 1);
			line.Trim();
		}
		if (!inBlock && line.StartsWith("service ")) {
			line.Remove(0, 8);
			int32 brace = line.FindFirst('{');
			if (brace >= 0)
				line.Truncate(brace);
			line.Trim();
			service = ServiceInfo();
			service.name = line;
			service.enabled = !commented;
			service.commented = commented;
			service.first = i;
			inBlock = true;
		} else if (inBlock && line.StartsWith("launch")) {
			line.Remove(0, 6);
			line.Trim();
			service.command = line;
		} else if (inBlock && line.StartsWith("disabled")) {
			line.Remove(0, 8);
			line.Trim();
			if (line != "false" && !commented)
				service.enabled = false;
		} else if (inBlock && line == "}") {
			service.last = i;
			services.push_back(service);
			inBlock = false;
		}
	}
}


static std::vector<ServiceInfo>
LoadServices()
{
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(SettingsFile("services").String()), lines);
	std::vector<ServiceInfo> services;
	ParseServices(lines, services);
	return services;
}


static std::vector<Card>
BuildServiceCards()
{
	std::vector<Card> cards;
	std::vector<ServiceInfo> services = LoadServices();
	BString path = SettingsFile("services");
	for (size_t i = 0; i < services.size(); i++) {
		const ServiceInfo& service = services[i];
		Card card;
		card.title = service.name;
		bool running = service.enabled && IsProgramRunning(service.command);
		card.subtitle = !service.enabled ? "Off" : (running ? "Running" : "Stopped");
		card.status = running ? kUpColor : (service.enabled ? kDownColor : kIdleColor);
		card.Add("Command", service.command);
		card.Add("Settings file", path);
		cards.push_back(card);
	}
	return cards;
}


// Switches a service on or off in Haiku's services file. net_server watches the file and starts
// or stops the service itself.
static status_t
SetServiceEnabled(const BString& name, bool enabled)
{
	BString path = SettingsFile("services");
	std::vector<BString> lines;
	SplitLines(ReadWholeFile(path.String()), lines);
	std::vector<ServiceInfo> services;
	ParseServices(lines, services);
	for (size_t i = 0; i < services.size(); i++) {
		const ServiceInfo& service = services[i];
		if (service.name != name)
			continue;
		if (enabled) {
			for (size_t j = service.first; j <= service.last; j++) {
				BString trimmed = Trimmed(lines[j]);
				if (service.commented && trimmed.ByteAt(0) == '#') {
					int32 hash = lines[j].FindFirst('#');
					lines[j].Remove(hash, 1);
				}
			}
			// drop a "disabled true" line
			for (size_t j = service.last; j > service.first; j--) {
				BString trimmed = Trimmed(lines[j]);
				if (trimmed.StartsWith("disabled") && trimmed.FindFirst("false") < 0)
					lines.erase(lines.begin() + j);
			}
		} else if (service.commented) {
			return B_OK;
		} else {
			bool present = false;
			for (size_t j = service.first; j <= service.last; j++)
				if (Trimmed(lines[j]).StartsWith("disabled"))
					present = true;
			if (!present)
				lines.insert(lines.begin() + service.last, BString("\tdisabled true"));
		}
		return WriteWholeFile(path.String(), JoinLines(lines));
	}
	return B_NAME_NOT_FOUND;
}


// The first wireless interface, if the computer has one.
static bool
FindWirelessDevice(BString& name)
{
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		BNetworkDevice device(interface.Name());
		if (device.IsWireless()) {
			name = interface.Name();
			return true;
		}
	}
	return false;
}


static const char*
SecurityText(const wireless_network& network)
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


static bool
NetworkIsOpen(const wireless_network& network)
{
	return network.authentication_mode == B_NETWORK_AUTHENTICATION_NONE
		&& (network.flags & B_NETWORK_IS_ENCRYPTED) == 0;
}


// The networks the last scan found: one entry per name, strongest signal first.
static void
ListNetworks(const BString& deviceName, std::vector<wireless_network>& networks)
{
	BNetworkDevice device(deviceName.String());
	wireless_network* found = NULL;
	uint32 count = 0;
	if (device.GetNetworks(found, count) != B_OK)
		return;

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
	for (size_t i = 1; i < networks.size(); i++) {
		for (size_t j = i; j > 0
				&& networks[j].signal_strength > networks[j - 1].signal_strength; j--)
			std::swap(networks[j], networks[j - 1]);
	}
}


static BString
ConnectedNetworkName(const BString& deviceName)
{
	BNetworkDevice device(deviceName.String());
	uint32 cookie = 0;
	wireless_network network;
	if (device.GetNextAssociatedNetwork(cookie, network) == B_OK)
		return BString(network.name);
	return BString();
}


static std::vector<Card>
BuildWifiCards()
{
	std::vector<Card> cards;
	BString deviceName;
	if (!FindWirelessDevice(deviceName)) {
		Card card;
		card.title = "No Wi-Fi adapter";
		card.subtitle = "Wi-Fi";
		card.status = kIdleColor;
		card.Add("Status", BString("Haiku found no wireless network device."));
		cards.push_back(card);
		return cards;
	}

	BString connected = ConnectedNetworkName(deviceName);
	std::vector<wireless_network> networks;
	ListNetworks(deviceName, networks);
	if (networks.empty()) {
		Card card;
		card.title = "No networks yet";
		card.subtitle = "Wi-Fi";
		card.status = kIdleColor;
		card.Add("Status", BString("Searching. Press Scan again if the list stays empty."));
		cards.push_back(card);
	}
	for (size_t i = 0; i < networks.size(); i++) {
		const wireless_network& network = networks[i];
		bool isConnected = connected == network.name;
		Card card;
		card.title = network.name;
		card.subtitle = SecurityText(network);
		card.status = isConnected ? kUpColor : kIdleColor;
		BString signal;
		signal << static_cast<int32>(network.signal_strength) << " %";
		card.Add("Signal", signal);
		card.Add("State", BString(isConnected ? "Connected"
			: ((network.flags & B_NETWORK_IS_PERSISTENT) != 0 ? "Saved" : "Available")));
		cards.push_back(card);
	}
	return cards;
}


// Sets up one interface: automatic (DHCP) or a fixed IPv4 address. The values are written to
// Haiku's interfaces file and net_server applies them.
class InterfaceWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "InterfaceWindow")
	InterfaceWindow(const BMessenger& target)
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
	}

	virtual void
	MessageReceived(BMessage* message)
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

	virtual bool
	QuitRequested()
	{
		fTarget.SendMessage(kMsgConfigure + 1);
		return true;
	}

private:
	BString
	_Device()
	{
		BMenuItem* item = fDevices->Menu()->FindMarked();
		return item != NULL ? BString(item->Label()) : BString();
	}

	void
	_Load()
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
	_UpdateEnabled()
	{
		bool manual = fManual->Value() == B_CONTROL_ON;
		fAddress->SetEnabled(manual);
		fMask->SetEnabled(manual);
		fGateway->SetEnabled(manual);
	}

	void
	_Apply()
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


// One network in the join window: a status dot, the name, the security and the signal bars.
class WifiItem : public BListItem {
public:
	WifiItem(const wireless_network& network, bool connected)
		:
		BListItem(),
		fName(network.name),
		fSecurity(SecurityText(network)),
		fSignal(network.signal_strength),
		fConnected(connected),
		fSaved((network.flags & B_NETWORK_IS_PERSISTENT) != 0)
	{
	}

	virtual void
	Update(BView* owner, const BFont* font)
	{
		BListItem::Update(owner, font);
		SetHeight(48);
	}

	virtual void
	DrawItem(BView* owner, BRect frame, bool complete)
	{
		rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
			: ui_color(B_LIST_BACKGROUND_COLOR);
		rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
			: ui_color(B_LIST_ITEM_TEXT_COLOR);
		rgb_color quiet = Blend(text, background, 0.45f);

		owner->SetHighColor(background);
		owner->FillRect(frame);
		owner->SetDrawingMode(B_OP_COPY);

		// status dot
		owner->SetHighColor(fConnected ? kUpColor : Blend(text, background, 0.8f));
		owner->SetPenSize(1);
		owner->FillEllipse(BPoint(frame.left + 16, frame.top + 24), 4, 4);

		BFont bold(be_bold_font);
		owner->SetFont(&bold);
		owner->SetHighColor(text);
		float nameBottom = frame.top + 21;
		owner->DrawString(fName.String(), BPoint(frame.left + 32, nameBottom));

		owner->SetFont(be_plain_font);
		owner->SetHighColor(quiet);
		BString detail = fSecurity;
		if (fConnected)
			detail << "  \xc2\xb7  Connected";
		else if (fSaved)
			detail << "  \xc2\xb7  Saved";
		owner->DrawString(detail.String(), BPoint(frame.left + 32, frame.top + 38));

		// signal bars, the strong ones filled
		int32 level = (static_cast<int32>(fSignal) + 24) / 25;
		for (int32 i = 0; i < 4; i++) {
			float height = 5 + i * 4;
			float left = frame.right - 16 - (4 - i) * 7;
			owner->SetHighColor(i < level ? text : Blend(text, background, 0.8f));
			owner->FillRoundRect(BRect(left, frame.top + 31 - height, left + 4, frame.top + 31),
				1, 1);
		}
	}

private:
	static rgb_color
	Blend(rgb_color from, rgb_color to, float amount)
	{
		rgb_color color;
		color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
		color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
		color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
		color.alpha = 255;
		return color;
	}

	BString fName;
	BString fSecurity;
	uint8 fSignal;
	bool fConnected;
	bool fSaved;
};


// Joins or leaves a Wi-Fi network. Joining can take several seconds, during which the window
// does not respond.
class WifiWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "WifiWindow")
	WifiWindow(const BMessenger& target)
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
	}

	virtual void
	MessageReceived(BMessage* message)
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

	virtual bool
	QuitRequested()
	{
		fTarget.SendMessage(kMsgWifiClosed);
		return true;
	}

private:
	// Lists the networks again; keepName stays selected, else the connected one, else the first.
	void
	_Fill(const BString& keepName)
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
	_Selected()
	{
		int32 index = fList->CurrentSelection();
		if (index < 0 || static_cast<size_t>(index) >= fNetworks.size())
			return NULL;
		return &fNetworks[index];
	}

	void
	_UpdateControls()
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
	_Finish(const BString& text, const BString& name)
	{
		fStatus->SetText(text.String());
		fPassword->SetText("");
		_Fill(name);
		fTarget.SendMessage(kMsgTick);
	}

	void
	_Join()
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
	_Leave()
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


class NetworkWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "NetworkWindow")
	NetworkWindow(int32 page)
		:
		BWindow(BRect(140, 100, 1000, 640), "Network", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fRunner(NULL),
		fInterfaceWindow(NULL),
		fWifiWindow(NULL)
	{
		_Build();
		// the layout would shrink the window to its smallest useful size
		ResizeTo(860, 620);
		fSidebar->Select(std::max<int32>(0, std::min<int32>(page, 3)));
		_Refresh();
		fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick), kInterval);
	}

	~NetworkWindow()
	{
		delete fRunner;
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMsgTick:
				_Refresh();
				break;
			case kMsgPage:
			{
				int32 index = fSidebar->CurrentSelection();
				if (index >= 0)
					fPages->SetVisibleItem(index);
				if (index == 1)
					_ScanWifi();
				_Refresh();
				break;
			}
			case kMsgApplyHosts:
			{
				status_t status = WriteWholeFile(SettingsFile("hosts").String(),
					BString(fHosts->Text()));
				if (status != B_OK) {
					BString text("The hosts file could not be saved: ");
					text << strerror(status);
					(new BAlert("Hosts file", text.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
						B_WARNING_ALERT))->Go();
				}
				_Refresh();
				break;
			}
			case kMsgConfigure:
				if (fInterfaceWindow != NULL && fInterfaceWindow->Lock()) {
					fInterfaceWindow->Activate();
					fInterfaceWindow->Unlock();
				} else {
					fInterfaceWindow = new InterfaceWindow(BMessenger(this));
					fInterfaceWindow->Show();
				}
				break;
			case kMsgConfigure + 1:
				fInterfaceWindow = NULL;
				break;
			case kMsgWifiWindow:
				if (fWifiWindow != NULL && fWifiWindow->Lock()) {
					fWifiWindow->Activate();
					fWifiWindow->Unlock();
				} else {
					fWifiWindow = new WifiWindow(BMessenger(this));
					fWifiWindow->Show();
				}
				break;
			case kMsgWifiClosed:
				fWifiWindow = NULL;
				break;
			case kMsgWifiShow:
				fSidebar->Select(1);
				Activate();
				break;
			case kMsgWifiScan:
				_ScanWifi();
				break;
			case kMsgApplyNames:
				_ApplyNames();
				break;
			case kMsgToggleService:
			{
				BString name;
				int32 value = 0;
				if (message->FindString("name", &name) == B_OK
					&& message->FindInt32("be:value", &value) == B_OK) {
					bool on = value != 0;
					status_t status = SetServiceEnabled(name, on);
					if (status != B_OK) {
						BString text("Could not change ");
						text << name << ": " << strerror(status);
						(new BAlert("Services", text.String(), "OK"))->Go();
					}
				}
				break;
			}
			default:
				BWindow::MessageReceived(message);
		}
	}

private:
	void
	_Build()
	{
		fSidebar = new BListView("sidebar");
		fSidebar->AddItem(new BStringItem("Overview"));
		fSidebar->AddItem(new BStringItem("Wi-Fi"));
		fSidebar->AddItem(new BStringItem("Name and DNS"));
		fSidebar->AddItem(new BStringItem("Services"));
		fSidebar->SetSelectionMessage(new BMessage(kMsgPage));
		BScrollView* sidebar = new BScrollView("sidebarScroll", fSidebar, 0, false, false,
			B_NO_BORDER);
		sidebar->SetExplicitMinSize(BSize(180, 200));
		sidebar->SetExplicitMaxSize(BSize(180, B_SIZE_UNLIMITED));

		fPages = new BCardLayout();
		BView* pages = new BView("pages", 0, fPages);

		pages->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
		fOverview = new CardListView("overview");
		fWifi = new CardListView("wifi");
		fNames = new CardListView("names");
		fServices = new CardListView("services");
		CardListView* lists[4] = {fOverview, fWifi, fNames, fServices};
		for (int32 i = 0; i < 4; i++) {
			BScrollView* scroll = new BScrollView("scroll", lists[i], 0, false, true,
				B_NO_BORDER);
			scroll->SetExplicitPreferredSize(BSize(640, 440));
			scroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
			BView* page = new BView("page", 0);
			BGroupLayout* layout = new BGroupLayout(B_VERTICAL, 10);
			layout->SetInsets(14);
			page->SetLayout(layout);
			layout->AddView(scroll);
			if (i == 0) {
				BView* buttons = new BView("buttons", 0);
				buttons->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
				BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
				buttonsLayout->SetInsets(0);
				buttons->SetLayout(buttonsLayout);
				buttonsLayout->AddView(new BButton("Configure an interface" B_UTF8_ELLIPSIS,
					new BMessage(kMsgConfigure)));
				buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
				buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
				layout->AddView(buttons);
			} else if (i == 1) {
				BView* buttons = new BView("buttons", 0);
				buttons->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
				BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
				buttonsLayout->SetInsets(0);
				buttons->SetLayout(buttonsLayout);
				buttonsLayout->AddView(new BButton("Join a network" B_UTF8_ELLIPSIS,
					new BMessage(kMsgWifiWindow)));
				buttonsLayout->AddView(new BButton("Scan again", new BMessage(kMsgWifiScan)));
				buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
				buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
				layout->AddView(buttons);
			} else if (i == 2) {
				layout->AddView(_BuildNameForm());
			} else {
				layout->AddView(_BuildServiceForm());
			}
			fPages->AddView(page);
		}

		BGroupLayout* root = new BGroupLayout(B_HORIZONTAL, 0);
		SetLayout(root);
		root->AddView(sidebar);
		root->AddView(pages);
	}

	BView*
	_BuildNameForm()
	{
		BView* form = new BView("nameForm", 0);
		BGroupLayout* layout = new BGroupLayout(B_VERTICAL, 6);
		layout->SetInsets(0);
		form->SetLayout(layout);
		std::vector<BString> servers;
		BString domain;
		ReadDnsServers(servers, domain);
		BString dns;
		for (size_t i = 0; i < servers.size(); i++) {
			if (i > 0)
				dns << " ";
			dns << servers[i];
		}
		fHostName = new BTextControl("hostname", "Host name:",
			TrimmedFirstLine(ReadWholeFile(SettingsFile("hostname").String())).String(), NULL);
		fDns = new BTextControl("dns", "DNS servers (separated by spaces):", dns.String(), NULL);
		fDomain = new BTextControl("domain", "Search domain:", domain.String(), NULL);
		layout->AddView(fHostName);
		layout->AddView(fDns);
		layout->AddView(fDomain);
		BButton* apply = new BButton("Apply", new BMessage(kMsgApplyNames));
		apply->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		layout->AddView(apply);

		BStringView* hostsLabel = new BStringView("hostsLabel", "Hosts file");
		hostsLabel->SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
		layout->AddView(hostsLabel);
		fHosts = new BTextView("hosts");
		fHosts->SetText(ReadWholeFile(SettingsFile("hosts").String()).String());
		fHosts->SetFontAndColor(be_fixed_font);
		BScrollView* hostsScroll = new BScrollView("hostsScroll", fHosts, 0, false, true);
		hostsScroll->SetExplicitMinSize(BSize(300, 80));
		hostsScroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 110));
		layout->AddView(hostsScroll);
		BButton* applyHosts = new BButton("Save hosts file", new BMessage(kMsgApplyHosts));
		applyHosts->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
		layout->AddView(applyHosts);
		return form;
	}

	BView*
	_BuildServiceForm()
	{
		BView* form = new BView("serviceForm", 0);
		BGroupLayout* layout = new BGroupLayout(B_VERTICAL, 4);
		layout->SetInsets(0);
		form->SetLayout(layout);
		std::vector<ServiceInfo> services = LoadServices();
		for (size_t i = 0; i < services.size(); i++) {
			BMessage* message = new BMessage(kMsgToggleService);
			message->AddString("name", services[i].name);
			BString label("Start ");
			label << services[i].name << " (" << services[i].command << ")";
			BCheckBox* box = new BCheckBox("service", label.String(), message);
			box->SetValue(services[i].enabled ? B_CONTROL_ON : B_CONTROL_OFF);
			fServiceBoxes.push_back(box);
			layout->AddView(box);
		}
		return form;
	}

	void
	_ApplyNames()
	{
		BString hostName = Trimmed(fHostName->Text());
		BString problems;
		if (hostName.Length() > 0) {
			status_t status = SaveHostName(hostName);
			if (status != B_OK)
				problems << "The host name could not be saved: " << strerror(status) << "\n";
		}
		std::vector<BString> servers;
		BString text = fDns->Text();
		text.ReplaceAll(",", " ");
		int32 start = 0;
		while (start < text.Length()) {
			int32 end = text.FindFirst(' ', start);
			if (end < 0)
				end = text.Length();
			BString server;
			text.CopyInto(server, start, end - start);
			server.Trim();
			start = end + 1;
			if (server.Length() == 0)
				continue;
			if (!IsIPv4(server) && server.FindFirst(':') < 0) {
				problems << server << " is not an IP address.\n";
				continue;
			}
			servers.push_back(server);
		}
		status_t status = SaveDns(servers, Trimmed(fDomain->Text()));
		if (status != B_OK)
			problems << "The DNS settings could not be applied: " << strerror(status) << "\n";
		if (problems.Length() > 0)
			(new BAlert("Name and DNS", problems.String(), "OK", NULL, NULL, B_WIDTH_AS_USUAL,
				B_WARNING_ALERT))->Go();
		_Refresh();
	}

	void
	_ScanWifi()
	{
		BString deviceName;
		if (!FindWirelessDevice(deviceName))
			return;
		BNetworkDevice device(deviceName.String());
		// do not wait: the list fills in on the next ticks
		device.Scan(false, true);
	}

	void
	_Refresh()
	{
		switch (fSidebar->CurrentSelection()) {
			case 1:
				fWifi->SetCards(BuildWifiCards());
				break;
			case 2:
				fNames->SetCards(BuildNameCards());
				break;
			case 3:
				fServices->SetCards(BuildServiceCards());
				break;
			default:
				fOverview->SetCards(BuildInterfaceCards());
				break;
		}
	}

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


class NetworkApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "NetworkApp")
	NetworkApp(int32 page)
		:
		BApplication(kSignature),
		fPage(page),
		fWindow(NULL),
		fJoin(false)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		fWindow = new NetworkWindow(fPage);
		fWindow->Show();
		if (fJoin)
			fWindow->PostMessage(kMsgWifiWindow);
	}

	// "--join" shows the Wi-Fi page and the window to join a network, also when the panel is
	// already open.
	virtual void
	ArgvReceived(int32 argc, char** argv)
	{
		for (int32 i = 1; i < argc; i++) {
			if (strcmp(argv[i], "--join") != 0)
				continue;
			fPage = 1;
			fJoin = true;
			if (fWindow != NULL) {
				fWindow->PostMessage(kMsgWifiShow);
				fWindow->PostMessage(kMsgWifiWindow);
			}
		}
	}

private:
	int32 fPage;
	NetworkWindow* fWindow;
	bool fJoin;
};


// "NocturneNetwork --page 2" opens on the third page: Overview, Wi-Fi, Name and DNS, Services.
int
main(int argc, char** argv)
{
	int32 page = 0;
	if (argc == 3 && strcmp(argv[1], "--page") == 0)
		page = atoi(argv[2]);
	Nocturne::Log::Start("NocturneNetwork");
	try {
		NetworkApp app(page);
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
