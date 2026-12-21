/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef POPUP_MENU_BUILDER_H
#define POPUP_MENU_BUILDER_H


#include <FindDirectory.h>
#include <Menu.h>
#include <PopUpMenu.h>


class PopupMenuBuilder {
public:
	// The Haiku menu: applications, preferences, restart, shut down.
	static BPopUpMenu* Build();

private:
	static void _FillFolder(BMenu* menu, directory_which which);
};


#endif	// POPUP_MENU_BUILDER_H
