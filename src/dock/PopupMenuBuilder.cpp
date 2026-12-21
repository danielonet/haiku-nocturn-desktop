/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PopupMenuBuilder.h"

#include <algorithm>
#include <vector>

#include <Directory.h>
#include <FindDirectory.h>
#include <Menu.h>
#include <MenuItem.h>
#include <Message.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <String.h>

#include "DockDefs.h"


BPopUpMenu*
PopupMenuBuilder::Build()
{
	BPopUpMenu* menu = new BPopUpMenu("haiku", false, false);
	menu->AddItem(new BMenuItem("About Haiku", new BMessage('abou')));
	menu->AddItem(
		new BMenuItem("Add to the dock" B_UTF8_ELLIPSIS, new BMessage(kDockMsgAddItem)));
	menu->AddSeparatorItem();
	BMenu* apps = new BMenu("Applications");
	_FillFolder(apps, B_SYSTEM_APPS_DIRECTORY);
	menu->AddItem(apps);
	BMenu* prefs = new BMenu("Preferences");
	_FillFolder(prefs, B_SYSTEM_PREFERENCES_DIRECTORY);
	menu->AddItem(prefs);
	menu->AddItem(new BMenuItem("Arrange desktop icons", new BMessage('icns')));
	menu->AddSeparatorItem();
	menu->AddItem(new BMenuItem("Restart", new BMessage('rest')));
	menu->AddItem(new BMenuItem("Shut down", new BMessage('shut')));
	return menu;
}


void
PopupMenuBuilder::_FillFolder(BMenu* menu, directory_which which)
{
	BPath path;
	find_directory(which, &path);
	BDirectory dir(path.Path());
	entry_ref ref;
	std::vector<BString> names;
	while (dir.GetNextRef(&ref) == B_OK)
		names.push_back(BString(ref.name));
	// sorted, case-insensitive
	for (size_t i = 0; i < names.size(); i++)
		for (size_t j = i + 1; j < names.size(); j++)
			if (names[j].ICompare(names[i]) < 0)
				std::swap(names[i], names[j]);
	for (size_t i = 0; i < names.size(); i++) {
		BPath p(path);
		p.Append(names[i].String());
		entry_ref r;
		if (get_ref_for_path(p.Path(), &r) != B_OK)
			continue;
		BMessage* m = new BMessage('open');
		m->AddRef("refs", &r);
		menu->AddItem(new BMenuItem(names[i].String(), m));
	}
}
