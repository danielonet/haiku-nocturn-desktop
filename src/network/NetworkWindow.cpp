/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NetworkWindow.h"

#include <algorithm>
#include <string.h>
#include <vector>

#include <Alert.h>
#include <Button.h>
#include <CardLayout.h>
#include <CheckBox.h>
#include <GroupLayout.h>
#include <InterfaceDefs.h>
#include <ListView.h>
#include <Message.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <NetworkDevice.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "NetworkCards.h"
#include "NetworkDefs.h"
#include "NetworkFiles.h"
#include "NetworkServices.h"
#include "NetworkText.h"
#include "NetworkWifi.h"
#include "NocturneScreenFit.h"


NetworkWindow::NetworkWindow(int32 page)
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

	Nocturne::FitWindowToScreen(this);
}


NetworkWindow::~NetworkWindow()
{
	delete fRunner;
}


void
NetworkWindow::MessageReceived(BMessage* message)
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


void
NetworkWindow::_Build()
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
NetworkWindow::_BuildNameForm()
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
NetworkWindow::_BuildServiceForm()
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
NetworkWindow::_ApplyNames()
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
NetworkWindow::_ScanWifi()
{
	BString deviceName;
	if (!FindWirelessDevice(deviceName))
		return;
	BNetworkDevice device(deviceName.String());
	// do not wait: the list fills in on the next ticks
	device.Scan(false, true);
}


void
NetworkWindow::_Refresh()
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
