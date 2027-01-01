/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "VitalsWindow.h"

#include <algorithm>
#include <net/if.h>
#include <string.h>
#include <vector>

#include <Alert.h>
#include <Button.h>
#include <CardLayout.h>
#include <Entry.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <ListView.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <NetworkInterface.h>
#include <NetworkRoster.h>
#include <OS.h>
#include <Roster.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <TextControl.h>
#include <View.h>
#include <Window.h>

#include "AppsPanel.h"
#include "NocturneFormat.h"
#include "NocturneScreenFit.h"
#include "ProcessHeader.h"
#include "VitalsDefs.h"
#include "VitalsDrawing.h"
#include "VitalsFormat.h"
#include "VitalsSampling.h"


using namespace Nocturne;


VitalsWindow::VitalsWindow(int32 page)
	:
	BWindow(BRect(100, 100, 1000, 640), "Nocturne Vitals", B_TITLED_WINDOW,
		B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fRunner(NULL),
	fCpuCount(1),
	fLastSample(0),
	fLastNetworkReceive(0),
	fLastNetworkSend(0),
	fTicks(0)
{
	system_info info;
	get_system_info(&info);
	fCpuCount = std::max<uint32>(1, info.cpu_count);
	fLastActive.resize(fCpuCount, 0);
	fCpu.resize(fCpuCount);

	_Build();
	_Sample();
	fSidebar->Select(std::max<int32>(0, std::min<int32>(page, fSidebar->CountItems() - 1)));
	fSidebar->MakeFocus();
	fRunner = new BMessageRunner(BMessenger(this), new BMessage(kMsgTick), kInterval);

	Nocturne::FitWindowToScreen(this);
}


VitalsWindow::~VitalsWindow()
{
	delete fRunner;
}


void
VitalsWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgTick:
			_Sample();
			break;
		case kMsgPage:
		{
			int32 index = fSidebar->CurrentSelection();
			if (index >= 0)
				fPages->SetVisibleItem(index);
			// these pages only sample while shown, so they would stay empty until the
			// next tick that samples them
			if (index == 3)
				fFileSystems->Refresh();
			else if (index == 4)
				_RefreshProcesses();
			break;
		}
		case kMsgSearch:
		case kMsgSort:
			_RefreshProcesses();
			break;
		case kMsgQuitTeam:
		{
			team_id team = _SelectedTeam();
			if (team >= 0)
				BMessenger(NULL, team).SendMessage(B_QUIT_REQUESTED);
			break;
		}
		case kMsgKillTeam:
		{
			team_id team = _SelectedTeam();
			if (team < 0)
				break;
			BString text("Force quit ");
			text << _SelectedName() << "?\n\nUnsaved work in it is lost.";
			BAlert* alert = new BAlert("Kill", text.String(), "Cancel", "Force quit", NULL,
				B_WIDTH_AS_USUAL, B_WARNING_ALERT);
			alert->SetShortcut(0, B_ESCAPE);
			if (alert->Go() == 1)
				kill_team(team);
			break;
		}
		case kMsgVolumeSelected:
		{
			BString root;
			BString name;
			message->FindString("root", &root);
			message->FindString("name", &name);
			fAppsPanel->SetVolume(root.String(), name.String());
			break;
		}
		default:
			BWindow::MessageReceived(message);
	}
}


void
VitalsWindow::_Build()
{
	fSidebar = new BListView("sidebar");
	fProcessorItem = new SidebarItem("Processor", kProcessorColor, &fCpuTotal, 100);
	fMemoryItem = new SidebarItem("Memory", kMemoryColor, &fMemoryUsed, 100);
	fNetworkItem = new SidebarItem("Network", kNetworkColor, &fNetworkReceive, 0);
	fSidebar->AddItem(fProcessorItem);
	fSidebar->AddItem(fMemoryItem);
	fSidebar->AddItem(fNetworkItem);
	fSidebar->AddItem(new SidebarItem("File systems", kDiskColor, NULL, 0));
	fSidebar->AddItem(new SidebarItem("Processes", kProcessorColor, NULL, 0));
	fSidebar->SetSelectionMessage(new BMessage(kMsgPage));
	fSidebar->Select(0);
	BScrollView* sidebar = new BScrollView("sidebarScroll", fSidebar, 0, false, false,
		B_NO_BORDER);
	sidebar->SetExplicitMinSize(BSize(210, 300));
	sidebar->SetExplicitMaxSize(BSize(210, B_SIZE_UNLIMITED));

	fPages = new BCardLayout();
	BView* pages = new BView("pages", 0, fPages);
	pages->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));

	// processor: the total, then one small graph for each CPU
	BView* processor = new BView("processor", 0);
	BGroupLayout* processorLayout = new BGroupLayout(B_VERTICAL, 10);
	processorLayout->SetInsets(14);
	processor->SetLayout(processorLayout);
	fProcessorGraph = new GraphView("cpu", kProcessorColor, &fCpuTotal, NULL, 100);
	processorLayout->AddView(fProcessorGraph, 3);
	BView* grid = new BView("cpus", 0);
	BGridLayout* gridLayout = new BGridLayout(10, 10);
	gridLayout->SetInsets(0);
	grid->SetLayout(gridLayout);
	for (uint32 i = 0; i < fCpuCount; i++) {
		GraphView* graph = new GraphView("cpu", kProcessorColor, &fCpu[i], NULL, 100);
		fCpuGraphs.push_back(graph);
		gridLayout->AddView(graph, i % 2, i / 2);
	}
	processorLayout->AddView(grid, 2);
	fProcessorStats = new StatsView("processorStats");
	processorLayout->AddView(fProcessorStats);
	fPages->AddView(processor);

	// memory
	BView* memory = new BView("memory", 0);
	BGroupLayout* memoryLayout = new BGroupLayout(B_VERTICAL, 10);
	memoryLayout->SetInsets(14);
	memory->SetLayout(memoryLayout);
	fMemoryGraph = new GraphView("memory", kMemoryColor, &fMemoryUsed, NULL, 100);
	memoryLayout->AddView(fMemoryGraph, 3);
	fSwapGraph = new GraphView("swap", kMemoryColor, &fSwapUsed, NULL, 100);
	memoryLayout->AddView(fSwapGraph, 1);
	fMemoryStats = new StatsView("memoryStats");
	memoryLayout->AddView(fMemoryStats);
	fPages->AddView(memory);

	// network
	BView* network = new BView("network", 0);
	BGroupLayout* networkLayout = new BGroupLayout(B_VERTICAL, 10);
	networkLayout->SetInsets(14);
	network->SetLayout(networkLayout);
	fNetworkGraph = new GraphView("network", kNetworkColor, &fNetworkReceive,
		&fNetworkSend);
	fNetworkGraph->SetSecondaryColor(kSendColor);
	networkLayout->AddView(fNetworkGraph, 3);
	fNetworkStats = new StatsView("networkStats");
	networkLayout->AddView(fNetworkStats);
	fPages->AddView(network);

	// file systems
	BView* files = new BView("files", 0);
	BGroupLayout* filesLayout = new BGroupLayout(B_VERTICAL, 10);
	filesLayout->SetInsets(14);
	files->SetLayout(filesLayout);
	fFileSystems = new FileSystemsView();
	filesLayout->AddView(fFileSystems);
	fAppsPanel = new AppsPanel();
	filesLayout->AddView(fAppsPanel, 10);
	fPages->AddView(files);

	// processes
	BView* processes = new BView("processes", 0);
	BGroupLayout* processesLayout = new BGroupLayout(B_VERTICAL, 8);
	processesLayout->SetInsets(14);
	processes->SetLayout(processesLayout);
	fSearch = new BTextControl("search", NULL, "", new BMessage(kMsgSearch));
	fSearch->SetModificationMessage(new BMessage(kMsgSearch));
	processesLayout->AddView(fSearch);
	processesLayout->AddView(new ProcessHeader());
	fProcessList = new BListView("processList");
	fProcessList->SetFont(be_plain_font);
	BScrollView* scroll = new BScrollView("processScroll", fProcessList, 0, false, true);
	processesLayout->AddView(scroll);
	BView* buttons = new BView("buttons", 0);
	BGroupLayout* buttonsLayout = new BGroupLayout(B_HORIZONTAL, 8);
	buttonsLayout->SetInsets(0);
	buttons->SetLayout(buttonsLayout);
	buttonsLayout->AddView(new BButton("Quit", new BMessage(kMsgQuitTeam)));
	buttonsLayout->AddView(new BButton("Force quit", new BMessage(kMsgKillTeam)));
	buttonsLayout->AddItem(BSpaceLayoutItem::CreateGlue());
	buttons->SetExplicitAlignment(BAlignment(B_ALIGN_LEFT, B_ALIGN_VERTICAL_UNSET));
	processesLayout->AddView(buttons);
	fPages->AddView(processes);

	BGroupLayout* root = new BGroupLayout(B_HORIZONTAL, 0);
	SetLayout(root);
	root->AddView(sidebar);
	root->AddView(pages);
}


void
VitalsWindow::_Sample()
{
	bigtime_t now = system_time();
	bigtime_t elapsed = fLastSample == 0 ? kInterval : now - fLastSample;
	fLastSample = now;

	system_info info;
	get_system_info(&info);

	// CPU: the active time of each processor since the last sample
	std::vector<cpu_info> cpus(fCpuCount);
	get_cpu_info(0, fCpuCount, &cpus[0]);
	float total = 0;
	for (uint32 i = 0; i < fCpuCount; i++) {
		float percent = 0;
		if (fTicks > 0)
			percent = CpuPercent(cpus[i].active_time - fLastActive[i], elapsed);
		fLastActive[i] = cpus[i].active_time;
		fCpu[i].Add(percent);
		total += percent;
	}
	fCpuTotal.Add(total / fCpuCount);
	fCpuFrequency = cpus[0].current_frequency / 1000000;

	// memory, in pages
	double pageSize = B_PAGE_SIZE;
	double memoryTotal = static_cast<double>(info.max_pages) * pageSize;
	double memoryUsed = static_cast<double>(info.used_pages) * pageSize;
	double memoryCached = static_cast<double>(info.cached_pages) * pageSize;
	double swapTotal = static_cast<double>(info.max_swap_pages) * pageSize;
	double swapUsed = swapTotal - static_cast<double>(info.free_swap_pages) * pageSize;
	fMemoryUsed.Add(UsagePercent(memoryUsed, memoryTotal));
	fSwapUsed.Add(UsagePercent(swapUsed, swapTotal));

	// network, summed over the interfaces that are not the loopback
	uint64 receive = 0, send = 0;
	BNetworkRoster& roster = BNetworkRoster::Default();
	uint32 cookie = 0;
	BNetworkInterface interface;
	while (roster.GetNextInterface(&cookie, interface) == B_OK) {
		if ((interface.Flags() & IFF_LOOPBACK) != 0)
			continue;
		ifreq_stats stats;
		if (interface.GetStats(stats) == B_OK) {
			receive += stats.receive.bytes;
			send += stats.send.bytes;
		}
	}
	float receiveRate = 0, sendRate = 0;
	if (fTicks > 0 && receive >= fLastNetworkReceive && send >= fLastNetworkSend) {
		receiveRate = ByteRate(receive, fLastNetworkReceive, elapsed);
		sendRate = ByteRate(send, fLastNetworkSend, elapsed);
	}
	fLastNetworkReceive = receive;
	fLastNetworkSend = send;
	fNetworkReceive.Add(receiveRate);
	fNetworkSend.Add(sendRate);

	// sidebar values and captions
	fProcessorItem->SetValue(FormatPercent(fCpuTotal.Last()));
	fMemoryItem->SetValue(FormatPercent(fMemoryUsed.Last()));
	BString rate;
	rate << FormatBytes(receiveRate) << "/s";
	fNetworkItem->SetValue(rate);
	fSidebar->Invalidate();

	BString caption("Processor  ");
	caption << FormatPercent(fCpuTotal.Last());
	fProcessorGraph->SetCaption(caption);
	for (uint32 i = 0; i < fCpuGraphs.size(); i++) {
		BString cpuCaption("CPU ");
		cpuCaption << (i + 1) << "  " << FormatPercent(fCpu[i].Last());
		fCpuGraphs[i]->SetCaption(cpuCaption);
	}
	fProcessorStats->Clear();
	BString value;
	value << info.used_teams;
	fProcessorStats->Add("Teams", value);
	value = "";
	value << info.used_threads;
	fProcessorStats->Add("Threads", value);
	fProcessorStats->Add("Up", FormatDuration(now));
	value = "";
	value << fCpuFrequency << " MHz";
	fProcessorStats->Add("Frequency", value);

	BString memoryCaption("Memory  ");
	memoryCaption << FormatBytes(memoryUsed) << " of " << FormatBytes(memoryTotal) << "  ("
		<< FormatPercent(fMemoryUsed.Last()) << ")";
	fMemoryGraph->SetCaption(memoryCaption);
	BString swapCaption("Swap  ");
	swapCaption << FormatBytes(swapUsed) << " of " << FormatBytes(swapTotal);
	fSwapGraph->SetCaption(swapCaption);
	fMemoryStats->Clear();
	fMemoryStats->Add("Used", FormatBytes(memoryUsed));
	fMemoryStats->Add("Cached", FormatBytes(memoryCached));
	fMemoryStats->Add("Free", FormatBytes(memoryTotal - memoryUsed));
	value = "";
	value << static_cast<int64>(info.page_faults);
	fMemoryStats->Add("Page faults", value);

	BString networkCaption("Network  receiving ");
	networkCaption << FormatBytes(receiveRate) << "/s, sending " << FormatBytes(sendRate)
		<< "/s";
	fNetworkGraph->SetCaption(networkCaption);
	fNetworkStats->Clear();
	fNetworkStats->Add("Received", FormatBytes(static_cast<double>(receive)));
	fNetworkStats->Add("Sent", FormatBytes(static_cast<double>(send)));

	// only the visible page is redrawn, and the heavy pages only sample when shown
	int32 page = fSidebar->CurrentSelection();
	if (page == 3 && fTicks % 5 == 0)
		fFileSystems->Refresh();
	if (page == 4)
		_RefreshProcesses();
	// a parent's Invalidate() does not redraw children that draw themselves
	if (page == 0) {
		fProcessorGraph->Invalidate();
		for (size_t i = 0; i < fCpuGraphs.size(); i++)
			fCpuGraphs[i]->Invalidate();
		fProcessorStats->Invalidate();
	} else if (page == 1) {
		fMemoryGraph->Invalidate();
		fSwapGraph->Invalidate();
		fMemoryStats->Invalidate();
	} else if (page == 2) {
		fNetworkGraph->Invalidate();
		fNetworkStats->Invalidate();
	}
	fTicks++;
}


team_id
VitalsWindow::_SelectedTeam()
{
	int32 index = fProcessList->CurrentSelection();
	if (index < 0)
		return -1;
	return static_cast<ProcessItem*>(fProcessList->ItemAt(index))->Row().team;
}


BString
VitalsWindow::_SelectedName()
{
	int32 index = fProcessList->CurrentSelection();
	if (index < 0)
		return BString();
	return static_cast<ProcessItem*>(fProcessList->ItemAt(index))->Row().name;
}


ProcessItem*
VitalsWindow::_ItemFor(team_id team)
{
	for (int32 i = 0; i < fProcessList->CountItems(); i++) {
		ProcessItem* item = static_cast<ProcessItem*>(fProcessList->ItemAt(i));
		if (item->Row().team == team)
			return item;
	}
	return NULL;
}


void
VitalsWindow::_RefreshProcesses()
{
	bigtime_t now = system_time();
	bigtime_t elapsed = fLastProcessSample == 0 ? kInterval : now - fLastProcessSample;
	bool first = fLastProcessSample == 0;
	fLastProcessSample = now;
	team_id selected = _SelectedTeam();

	for (int32 i = 0; i < fProcessList->CountItems(); i++)
		static_cast<ProcessItem*>(fProcessList->ItemAt(i))->Row().seen = false;

	BString filter = fSearch->Text();
	int32 cookie = 0;
	team_info team;
	while (get_next_team_info(&cookie, &team) == B_OK) {
		BString name = _TeamName(team);
		ProcessItem* item = _ItemFor(team.team);
		if (filter.Length() > 0 && name.IFindFirst(filter) < 0) {
			if (item != NULL) {
				fProcessList->RemoveItem(item);
				delete item;
			}
			continue;
		}
		if (item == NULL) {
			item = new ProcessItem(team.team);
			fProcessList->AddItem(item);
		}
		ProcessRow& row = item->Row();
		row.seen = true;
		row.name = name;
		row.threads = team.thread_count;

		team_usage_info usage;
		bigtime_t used = 0;
		if (team.team == 1) {
			// the kernel team owns the idle threads, which only count unused time
			int32 threadCookie = 0;
			thread_info thread;
			while (get_next_thread_info(team.team, &threadCookie, &thread) == B_OK) {
				if (strncmp(thread.name, "idle thread", 11) != 0)
					used += thread.user_time + thread.kernel_time;
			}
		} else if (get_team_usage_info(team.team, B_TEAM_USAGE_SELF, &usage) == B_OK)
			used = usage.user_time + usage.kernel_time;
		row.cpu = TeamCpuPercent(used, row.lastTime, elapsed, first);
		row.lastTime = used;

		int64 memory = 0;
		ssize_t areaCookie = 0;
		area_info area;
		while (get_next_area_info(team.team, &areaCookie, &area) == B_OK)
			memory += area.ram_size;
		row.memory = memory;
	}

	for (int32 i = fProcessList->CountItems() - 1; i >= 0; i--) {
		ProcessItem* item = static_cast<ProcessItem*>(fProcessList->ItemAt(i));
		if (!item->Row().seen) {
			fProcessList->RemoveItem(i);
			delete item;
		}
	}
	fProcessList->SortItems(CompareProcesses);
	if (selected >= 0) {
		ProcessItem* item = _ItemFor(selected);
		if (item != NULL)
			fProcessList->Select(fProcessList->IndexOf(item));
	}
	fProcessList->Invalidate();
}


BString
VitalsWindow::_TeamName(const team_info& team)
{
	app_info info;
	if (be_roster->GetRunningAppInfo(team.team, &info) == B_OK) {
		BEntry entry(&info.ref);
		char name[B_FILE_NAME_LENGTH];
		if (entry.GetName(name) == B_OK)
			return BString(name);
	}
	return TeamNameFromArguments(team.args, team.team);
}
