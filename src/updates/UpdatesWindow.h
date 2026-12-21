/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef UPDATES_WINDOW_H
#define UPDATES_WINDOW_H


#include <set>
#include <vector>

#include <Button.h>
#include <CheckBox.h>
#include <Message.h>
#include <ScrollView.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <Window.h>

#include "CardsView.h"
#include "ChipsView.h"
#include "HeaderView.h"
#include "NocturneLog.h"


class UpdatesWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "UpdatesWindow")
	UpdatesWindow();
	virtual bool QuitRequested();
	virtual void MessageReceived(BMessage* message);

private:
	// The packages that can be installed: the ticked ones, or all of them.
	std::vector<BString> _Names(bool selectedOnly);
	void _StartCheck();
	void _Checked(BMessage* message);
	void _StartInstall(const std::vector<BString>& names);
	void _HandleLine(const BString& line);
	void _InstallDone(int32 result);
	void _UpdateFooter();
	void _UpdateHeader();
	BString _CheckedText() const;

	HeaderView* fHeader;
	ChipsView* fChips;
	CardsView* fCards;
	BScrollView* fScroll;
	BTextControl* fSearch;
	BButton* fUpdateAll;
	BButton* fCheckAgain;
	BCheckBox* fRestartOnly;
	BStringView* fSelectedText;
	BButton* fUpdateSelected;
	BButton* fPostpone;
	BCheckBox* fAutoRestart;
	int32 fState;
	int32 fDownloaded;
	int32 fTotal;
	int32 fInstalledCount;
	bool fInstallFailed = false;
	time_t fCheckedAt = 0;
	BString fError;
	BString fLastLine;
	BString fCurrentName;
	std::set<BString> fInstallNames;
};


#endif	// UPDATES_WINDOW_H
