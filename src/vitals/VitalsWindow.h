/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef VITALS_WINDOW_H
#define VITALS_WINDOW_H


#include <vector>

#include <CardLayout.h>
#include <ListView.h>
#include <MessageRunner.h>
#include <OS.h>
#include <String.h>
#include <TextControl.h>
#include <Window.h>

#include "AppsPanel.h"
#include "FileSystemsView.h"
#include "GraphView.h"
#include "History.h"
#include "NocturneLog.h"
#include "ProcessItem.h"
#include "SidebarItem.h"
#include "StatsView.h"


class VitalsWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "VitalsWindow")
	VitalsWindow(int32 page = 0);
	~VitalsWindow();
	virtual void MessageReceived(BMessage* message);

private:
	void _Build();
	void _Sample();
	team_id _SelectedTeam();
	BString _SelectedName();
	ProcessItem* _ItemFor(team_id team);
	void _RefreshProcesses();
	// the name of the application when it has one, else the first word of the arguments
	BString _TeamName(const team_info& team);

	BMessageRunner* fRunner;
	uint32 fCpuCount;
	bigtime_t fLastSample;
	bigtime_t fLastProcessSample = 0;
	uint64 fLastNetworkReceive;
	uint64 fLastNetworkSend;
	int32 fTicks;
	int32 fCpuFrequency = 0;
	std::vector<bigtime_t> fLastActive;

	History fCpuTotal;
	std::vector<History> fCpu;
	History fMemoryUsed;
	History fSwapUsed;
	History fNetworkReceive;
	History fNetworkSend;

	BListView* fSidebar;
	SidebarItem* fProcessorItem;
	SidebarItem* fMemoryItem;
	SidebarItem* fNetworkItem;
	BCardLayout* fPages;
	GraphView* fProcessorGraph;
	std::vector<GraphView*> fCpuGraphs;
	StatsView* fProcessorStats;
	GraphView* fMemoryGraph;
	GraphView* fSwapGraph;
	StatsView* fMemoryStats;
	GraphView* fNetworkGraph;
	StatsView* fNetworkStats;
	FileSystemsView* fFileSystems;
	AppsPanel* fAppsPanel;
	BTextControl* fSearch;
	BListView* fProcessList;
};


#endif	// VITALS_WINDOW_H
