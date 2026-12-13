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

#include <net/if.h>

#include <Application.h>
#include <Button.h>
#include <CardLayout.h>
#include <File.h>
#include <FindDirectory.h>
#include <Font.h>
#include <GroupLayout.h>
#include <ListItem.h>
#include <ListView.h>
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
#include <View.h>
#include <Window.h>


static const char* kSignature = "application/x-vnd.Nocturne-Network";
static const char* kPreferencesSignature = "application/x-vnd.Haiku-Network";
static const bigtime_t kInterval = 2000000;
static const uint32 kMsgTick = 'tick';
static const uint32 kMsgPage = 'page';
static const uint32 kMsgPreferences = 'pref';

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


// Reads "service NAME { launch COMMAND }" blocks. A block whose first line is commented out is
// switched off; the user's file overrides the system's.
static void
ReadServices(const char* path, std::vector<Card>& cards)
{
	BString content = ReadWholeFile(path);
	int32 start = 0;
	BString name;
	BString command;
	bool enabled = true;
	bool inBlock = false;
	while (start < content.Length()) {
		int32 end = content.FindFirst('\n', start);
		if (end < 0)
			end = content.Length();
		BString line;
		content.CopyInto(line, start, end - start);
		line.Trim();
		start = end + 1;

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
			name = line;
			command = "";
			enabled = !commented;
			inBlock = true;
		} else if (inBlock && line.StartsWith("launch")) {
			line.Remove(0, 6);
			line.Trim();
			command = line;
		} else if (inBlock && line == "}") {
			inBlock = false;
			Card card;
			card.title = name;
			bool running = enabled && IsProgramRunning(command);
			card.subtitle = !enabled ? "Off" : (running ? "Running" : "Stopped");
			card.status = running ? kUpColor : (enabled ? kDownColor : kIdleColor);
			card.Add("Command", command);
			card.Add("Settings file", BString(path));
			cards.push_back(card);
		}
	}
}


static std::vector<Card>
BuildServiceCards()
{
	std::vector<Card> cards;
	BPath user;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &user) == B_OK) {
		user.Append("network/services");
		ReadServices(user.Path(), cards);
	}
	if (cards.empty())
		ReadServices("/boot/system/settings/network/services", cards);
	return cards;
}


class NetworkWindow : public BWindow {
public:
	NetworkWindow(int32 page)
		:
		BWindow(BRect(140, 100, 1000, 640), "Network", B_TITLED_WINDOW,
			B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
		fRunner(NULL)
	{
		_Build();
		// the layout would shrink the window to its smallest useful size
		ResizeTo(860, 540);
		fSidebar->Select(std::max<int32>(0, std::min<int32>(page, 2)));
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
				_Refresh();
				break;
			}
			case kMsgPreferences:
				be_roster->Launch(kPreferencesSignature);
				break;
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
		fNames = new CardListView("names");
		fServices = new CardListView("services");
		CardListView* lists[3] = {fOverview, fNames, fServices};
		for (int32 i = 0; i < 3; i++) {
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
				BButton* preferences = new BButton("Haiku Network preferences" B_UTF8_ELLIPSIS,
					new BMessage(kMsgPreferences));
				preferences->SetExplicitAlignment(
					BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
				layout->AddView(preferences);
			}
			fPages->AddView(page);
		}

		BGroupLayout* root = new BGroupLayout(B_HORIZONTAL, 0);
		SetLayout(root);
		root->AddView(sidebar);
		root->AddView(pages);
	}

	void
	_Refresh()
	{
		switch (fSidebar->CurrentSelection()) {
			case 1:
				fNames->SetCards(BuildNameCards());
				break;
			case 2:
				fServices->SetCards(BuildServiceCards());
				break;
			default:
				fOverview->SetCards(BuildInterfaceCards());
				break;
		}
	}

	BMessageRunner* fRunner;
	BListView* fSidebar;
	BCardLayout* fPages;
	CardListView* fOverview;
	CardListView* fNames;
	CardListView* fServices;
};


class NetworkApp : public BApplication {
public:
	NetworkApp(int32 page)
		:
		BApplication(kSignature),
		fPage(page)
	{
	}

	virtual void
	ReadyToRun()
	{
		(new NetworkWindow(fPage))->Show();
	}

private:
	int32 fPage;
};


// "NocturneNetwork --page 2" opens on the third page: Overview, Name and DNS, Services.
int
main(int argc, char** argv)
{
	int32 page = 0;
	if (argc == 3 && strcmp(argv[1], "--page") == 0)
		page = atoi(argv[2]);
	NetworkApp app(page);
	app.Run();
	return 0;
}
