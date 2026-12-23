/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef KEYMAP_WINDOW_H
#define KEYMAP_WINDOW_H


#include <vector>

#include <Button.h>
#include <FilePanel.h>
#include <Keymap.h>
#include <ListView.h>
#include <MenuBar.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Path.h>
#include <TextControl.h>
#include <Window.h>

#include "KeyboardView.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"


class KeymapWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "KeymapWindow")
								KeymapWindow();
	virtual						~KeymapWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Use(const BPath& path);
			void				_UseBytes(const std::vector<char>& data);
			void				_Reload();
			void				_UpdateSwapButton();
			void				_SelectCurrent();
			void				_SetSelection(BListView* list, int32 index, uint32 what);
			void				_SetIso(bool iso);
			void				_Save(const BMessage* message);
			void				_Open(const BMessage* message);

			std::vector<BPath>	fSystemKeymaps;
			std::vector<BPath>	fUserKeymaps;
			std::vector<char>	fOriginal;
			BKeymap				fKeymap;
			BMenuBar*			fMenuBar;
			BMenuItem*			fAnsiItem;
			BMenuItem*			fIsoItem;
			BListView*			fSystemList;
			BListView*			fUserList;
			KeyboardView*		fKeyboard;
			BMenu*				fDeadMenu;
			BButton*			fSwapButton;
			BTextControl*		fSample;
			BFilePanel*			fOpenPanel;
			BFilePanel*			fSavePanel;
			BMessageRunner*		fPoller;
			Nocturne::Settings	fSettings;
};


#endif	// KEYMAP_WINDOW_H
