/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DISK_USAGE_WINDOW_H
#define DISK_USAGE_WINDOW_H


#include <View.h>
#include <Window.h>
#include <vector>

#include "IconView.h"
#include "InfoView.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"
#include "Scanner.h"
#include "Views.h"


class BButton;
class BMenuBar;
class BStringView;


class DiskUsageWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "DiskUsageWindow")
								DiskUsageWindow();
	virtual						~DiskUsageWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			BMenuBar*			_BuildMenu();
			BView*				_BuildInfoPanel();
			void				_ReadDisks();
			void				_Scan(dev_t device);
			void				_StopScan();
			void				_Show(Node* folder, Node* selected = NULL);
			void				_Update();
			void				_UpdateInfo();
			// the used space of the disk shown
			off_t				_Used() const;
			bool				_CanTrash(const Node* node) const;
			void				_ShowInfo(bool show);
			void				_CollapseInfo(bool collapse);
			void				_Open();
			void				_Trash();

			Nocturne::Settings	fSettings;
			std::vector<Disk>	fDisks;
			dev_t				fDevice;
			Scan*				fScan;
			Node*				fRoot;
			Node*				fFolder;
			// what was clicked, in fFolder or deeper; NULL for none
			Node*				fSelected;
			bool				fInfoShown;
			bool				fInfoCollapsed;

			DisksView*			fDisksView;
			RingView*			fRings;
			LargestView*		fLargest;
			BView*				fInfoPanel;
			IconView*			fInfoIcon;
			BStringView*		fInfoTitle;
			InfoView*			fInfo;
			BStringView*		fStatus;
			BButton*			fCollapseButton;
			BButton*			fTrashButton;
			BButton*			fOpenButton;
};


#endif	// DISK_USAGE_WINDOW_H
