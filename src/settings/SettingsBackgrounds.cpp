/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsWindow.h"

#include <algorithm>
#include <string.h>
#include <vector>

#include <Box.h>
#include <Button.h>
#include <Font.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <GroupView.h>
#include <InterfaceDefs.h>
#include <MenuField.h>
#include <MenuItem.h>
#include <Message.h>
#include <Path.h>
#include <PopUpMenu.h>
#include <SpaceLayoutItem.h>
#include <StringView.h>
#include <SupportDefs.h>
#include <View.h>

#include "NocturneApps.h"
#include "NocturneFonts.h"
#include "NocturneLog.h"
#include "NocturnePalette.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"
#include "NocturneWeather.h"
#include "PlacePicker.h"
#include "SettingsActions.h"

using namespace Nocturne;


BView*
SettingsWindow::_BackgroundsPage()
{
	BGroupLayout* g;
	BView* v = _Page(g);
	g->AddView(_Title("Backgrounds", NULL));
	g->AddView(new BStringView(NULL, "A picture for each desktop. A change shows at once."));

	BPath choices[kDesktops];
	WallpaperChoices(choices);
	std::vector<BPath> pictures;
	ListWallpapers(pictures);

	BView* grid = new BView("desktops", 0);
	BGridLayout* gridLayout = new BGridLayout(B_USE_BIG_SPACING, B_USE_BIG_SPACING);
	gridLayout->SetInsets(0);
	grid->SetLayout(gridLayout);
	for (int32 i = 0; i < kDesktops; i++) {
		BPopUpMenu* menu = new BPopUpMenu("pictures");
		bool marked = false;
		for (size_t j = 0; j < pictures.size(); j++)
			marked |= _AddPicture(menu, i, pictures[j], choices[i]);
		if (!marked)
			_AddPicture(menu, i, choices[i], choices[i]);
		menu->AddSeparatorItem();
		BMessage* other = new BMessage(kMsgWallpaperOther);
		other->AddInt32("desktop", i);
		menu->AddItem(new BMenuItem("Other image" B_UTF8_ELLIPSIS, other));
		fWallpaperMenus[i] = menu;

		BGroupLayout* card;
		BBox* cardBox = _Panel(card);
		card->SetInsets(12, 10, 12, 12);
		card->SetSpacing(8);
		fWallpaperTitles[i] = new BStringView(NULL, "");
		BFont bold(be_bold_font);
		fWallpaperTitles[i]->SetFont(&bold);
		card->AddView(fWallpaperTitles[i]);
		fWallpaperThumbs[i] = new ThumbnailView();
		card->AddView(fWallpaperThumbs[i]);

		BGroupView* pick = new BGroupView(B_HORIZONTAL, 8);
		pick->GroupLayout()->SetInsets(0);
		pick->AddChild(new BMenuField("pick", NULL, menu));
		pick->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
		BString tag("Desktop ");
		tag << i + 1;
		BStringView* tagView = new BStringView(NULL, tag.String());
		tagView->SetHighUIColor(B_CONTROL_HIGHLIGHT_COLOR);
		pick->AddChild(tagView);
		card->AddView(pick);
		gridLayout->AddView(cardBox, i % 2, i / 2);
	}
	g->AddView(grid);
	_RefreshBackgrounds();

	// the buttons stay on the left, as on every Nocturne page
	BGroupView* buttons = new BGroupView(B_HORIZONTAL, 8);
	buttons->GroupLayout()->SetInsets(0);
	BButton* defaults = new BButton("Use the four Nocturne desktops",
		new BMessage(kMsgWallpaperDefault));
	defaults->MakeDefault(true);
	buttons->AddChild(defaults);
	BMessage* browse = new BMessage(kMsgWallpaperOther);
	browse->AddInt32("desktop", std::min(current_workspace(), kDesktops - 1));
	buttons->AddChild(new BButton("Browse custom backgrounds" B_UTF8_ELLIPSIS, browse));
	buttons->GroupLayout()->AddItem(BSpaceLayoutItem::CreateGlue());
	g->AddView(buttons);
	g->AddItem(BSpaceLayoutItem::CreateGlue());
	return v;
}


void
SettingsWindow::_RefreshBackgrounds()
{
	BPath choices[kDesktops];
	WallpaperChoices(choices);
	for (int32 i = 0; i < kDesktops; i++) {
		BString name = choices[i].Leaf();
		int32 dot = name.FindLast('.');
		if (dot > 0)
			name.Truncate(dot);
		int32 dash = name.FindLast(" - ");
		if (dash >= 0)
			name.Remove(0, dash + 3);
		BString title("Desktop ");
		title << i + 1 << " \xe2\x80\x94 " << name;
		fWallpaperTitles[i]->SetText(title.String());
		fWallpaperThumbs[i]->SetPath(choices[i].Path());
	}
}


bool
SettingsWindow::_AddPicture(BPopUpMenu* menu, int32 desktop, const BPath& picture, const BPath& current,
	int32 at)
{
	BString label = picture.Leaf();
	int32 dot = label.FindLast('.');
	if (dot > 0)
		label.Truncate(dot);
	BMessage* message = new BMessage(kMsgWallpaperPick);
	message->AddInt32("desktop", desktop);
	message->AddString("path", picture.Path());
	BMenuItem* item = new BMenuItem(label.String(), message);
	bool isCurrent = strcmp(picture.Path(), current.Path()) == 0;
	item->SetMarked(isCurrent);
	menu->AddItem(item, at < 0 ? menu->CountItems() : at);
	return isCurrent;
}


void
SettingsWindow::_SetWallpaper(int32 desktop, const char* path)
{
	Settings wallpaper("wallpaper");
	wallpaper.Load();
	BString key("desktop");
	key << desktop + 1;
	wallpaper.Set(key.String(), path);
	wallpaper.Save();
	ApplyNocturneWallpaper(true);
	_RefreshBackgrounds();
}
