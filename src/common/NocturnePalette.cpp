/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturnePalette.h"

#include "NocturneTerminal.h"

#include <string.h>

#include <DefaultColors.h>
#include <Message.h>

namespace Nocturne {

const char* const kAccentNames[7] = {"Yellow", "Orange", "Red", "Green", "Blue", "Violet", "Gray"};

static const uint32 kDarkAccents[7] = {
	0xf5c542, 0xe8955a, 0xe06c62, 0x59b48a, 0x6aa4e8, 0xa38be0, 0x9aa3b2};
// Dracula's own colors (draculatheme.com): yellow, orange, red, green, cyan, purple and a
// light gray taken from its comment color.
static const uint32 kDraculaAccents[7] = {
	0xf1fa8c, 0xffb86c, 0xff5555, 0x50fa7b, 0x8be9fd, 0xbd93f9, 0x8f98c0};
static const uint32 kSepiaAccents[7] = {
	0xc98a1e, 0xc4622a, 0xb3392f, 0x4a8a5e, 0x3b6ea8, 0x6f55a8, 0x7d7566};

rgb_color
Hex(uint32 v)
{
	rgb_color c = {
		static_cast<uint8>(v >> 16), static_cast<uint8>(v >> 8), static_cast<uint8>(v), 255};
	return c;
}


static rgb_color
Darken(rgb_color c, float f)
{
	c.red = static_cast<uint8>(c.red * f);
	c.green = static_cast<uint8>(c.green * f);
	c.blue = static_cast<uint8>(c.blue * f);
	return c;
}


int32
AccentIndexFor(const char* name)
{
	if (name == NULL)
		return 0;
	for (int32 i = 0; i < 7; i++) {
		if (strcasecmp(name, kAccentNames[i]) == 0)
			return i;
	}
	return 0;
}


PaletteKind
KindFromName(const char* name)
{
	if (name != NULL && strcasecmp(name, "sepia") == 0)
		return kSepia;
	if (name != NULL && strcasecmp(name, "dracula") == 0)
		return kDracula;
	return kDark;
}


const char*
NameForKind(PaletteKind kind)
{
	if (kind == kSepia)
		return "sepia";
	return kind == kDracula ? "dracula" : "dark";
}


Palette
PaletteFor(PaletteKind kind, int32 accentIndex)
{
	if (accentIndex < 0 || accentIndex > 6)
		accentIndex = 0;
	Palette p;
	if (kind == kSepia) {
		p.desktop = Hex(0xe9dfc8);
		p.input = Hex(0xfbf7ee);
		p.body = Hex(0xf6f0e2);
		p.panel = Hex(0xf2ead8);
		p.header = Hex(0xece2cc);
		p.raised = Hex(0xe5d9bf);
		p.inactiveTab = Hex(0xddd0b2);
		p.hover = Hex(0xe6d6b2);
		p.hairline = Hex(0xd3c4a4);
		p.accent = Hex(kSepiaAccents[accentIndex]);
		// Sepia accents come in two strengths: a lighter one for fills and
		// a darker one for text and icons.
		p.accentText = accentIndex == 0 ? Hex(0x93600f) : Darken(p.accent, 0.78f);
		p.onTab = Hex(0x1e1406);
		p.selection = Hex(0xecd8a4);
		p.text = Hex(0x33261a);
		p.text2 = Hex(0x5f4a33);
		p.text3 = Hex(0x7a6347);
		p.success = Hex(0x3f7d55);
		p.failure = Hex(0xb3392f);
	} else if (kind == kDracula) {
		// a lighter night: Dracula's background is the window body, its darker
		// background the desktop and the inputs
		p.desktop = Hex(0x21222c);
		p.input = Hex(0x21222c);
		p.body = Hex(0x282a36);
		p.panel = Hex(0x2c2e3c);
		p.header = Hex(0x303243);
		p.raised = Hex(0x343746);
		p.inactiveTab = Hex(0x3a3d4f);
		p.hover = Hex(0x44475a);
		p.hairline = Hex(0x3d4052);
		p.accent = Hex(kDraculaAccents[accentIndex]);
		p.accentText = p.accent;
		p.onTab = Hex(0x282a36);
		p.selection = Hex(0x44475a);
		p.text = Hex(0xf8f8f2);
		p.text2 = Hex(0xc8cad6);
		p.text3 = Hex(0x8f98c0);
		p.success = Hex(0x50fa7b);
		p.failure = Hex(0xff5555);
	} else {
		p.desktop = Hex(0x14161b);
		p.input = Hex(0x101216);
		p.body = Hex(0x1b1e24);
		p.panel = Hex(0x1d2027);
		p.header = Hex(0x20232a);
		p.raised = Hex(0x262a33);
		p.inactiveTab = Hex(0x2a2e37);
		p.hover = Hex(0x2f3440);
		p.hairline = Hex(0x2c313b);
		p.accent = Hex(kDarkAccents[accentIndex]);
		p.accentText = p.accent;
		p.onTab = Hex(0x1a1606);
		p.selection = Hex(0x3a3420);
		p.text = Hex(0xe6e8ec);
		p.text2 = Hex(0xaab2bf);
		p.text3 = Hex(0x8b93a1);
		p.success = Hex(0x59b48a);
		p.failure = Hex(0xd9655b);
	}
	return p;
}


void
BuildUIColors(const Palette& p, BMessage* m)
{
	struct Entry {
		color_which which;
		rgb_color color;
	};

	const rgb_color border = Hex(0x3a3f4b);
	// Sepia borders come from the hairline; dark controls use a lighter line.
	rgb_color controlBorder = p.body.red > 128 ? Darken(p.hairline, 0.92f) : border;
	rgb_color shine = p.body.red > 128 ? p.input : p.hairline;
	rgb_color shadow = p.body.red > 128 ? Darken(p.hairline, 0.6f) : Hex(0x0b0c0f);
	rgb_color thumb = p.body.red > 128 ? Darken(p.hairline, 0.85f) : border;

	const Entry entries[] = {
		{B_PANEL_BACKGROUND_COLOR, p.body},
		{B_PANEL_TEXT_COLOR, p.text},
		{B_DOCUMENT_BACKGROUND_COLOR, p.input},
		{B_DOCUMENT_TEXT_COLOR, p.text},
		{B_CONTROL_BACKGROUND_COLOR, p.raised},
		{B_CONTROL_TEXT_COLOR, p.text},
		{B_CONTROL_BORDER_COLOR, controlBorder},
		{B_CONTROL_HIGHLIGHT_COLOR, p.accent},
		{B_CONTROL_MARK_COLOR, p.accentText},
		{B_NAVIGATION_BASE_COLOR, p.accent},
		{B_NAVIGATION_PULSE_COLOR, p.accent},
		{B_SHINE_COLOR, shine},
		{B_SHADOW_COLOR, shadow},
		{B_LINK_TEXT_COLOR, p.accentText},
		{B_LINK_HOVER_COLOR, p.text},
		{B_LINK_VISITED_COLOR, p.text2},
		{B_LINK_ACTIVE_COLOR, p.accentText},
		{B_MENU_BACKGROUND_COLOR, p.panel},
		{B_MENU_SELECTED_BACKGROUND_COLOR, p.hover},
		{B_MENU_ITEM_TEXT_COLOR, p.text},
		{B_MENU_SELECTED_ITEM_TEXT_COLOR, p.text},
		{B_MENU_SELECTED_BORDER_COLOR, p.accent},
		{B_LIST_BACKGROUND_COLOR, p.body},
		{B_LIST_SELECTED_BACKGROUND_COLOR, p.selection},
		{B_LIST_ITEM_TEXT_COLOR, p.text},
		{B_LIST_SELECTED_ITEM_TEXT_COLOR, p.text},
		{B_SCROLL_BAR_THUMB_COLOR, thumb},
		{B_TOOL_TIP_BACKGROUND_COLOR, p.hover},
		{B_TOOL_TIP_TEXT_COLOR, p.text},
		{B_STATUS_BAR_COLOR, p.accent},
		{B_SUCCESS_COLOR, p.success},
		{B_FAILURE_COLOR, p.failure},
		{B_WINDOW_TAB_COLOR, p.accent},
		{B_WINDOW_TEXT_COLOR, p.onTab},
		{B_WINDOW_INACTIVE_TAB_COLOR, p.inactiveTab},
		{B_WINDOW_INACTIVE_TEXT_COLOR, p.text2},
		{B_WINDOW_BORDER_COLOR, p.accent},
		{B_WINDOW_INACTIVE_BORDER_COLOR, p.inactiveTab},
	};
	for (size_t i = 0; i < sizeof(entries) / sizeof(entries[0]); i++)
		m->AddColor(ui_color_name(entries[i].which), entries[i].color);
}


status_t
ApplyPalette(PaletteKind kind, int32 accentIndex)
{
	BMessage colors;
	BuildUIColors(PaletteFor(kind, accentIndex), &colors);
	set_ui_colors(&colors);
	ApplyTerminalLook(kind, accentIndex);
	return B_OK;
}


status_t
ApplyStockColors()
{
	// set_ui_colors(NULL) does not bring the colors back, so Haiku's own values are sent for every
	// color Nocturne changes.
	static const color_which kWhich[] = {B_PANEL_BACKGROUND_COLOR, B_PANEL_TEXT_COLOR,
		B_DOCUMENT_BACKGROUND_COLOR, B_DOCUMENT_TEXT_COLOR, B_CONTROL_BACKGROUND_COLOR,
		B_CONTROL_TEXT_COLOR, B_CONTROL_BORDER_COLOR, B_CONTROL_HIGHLIGHT_COLOR,
		B_CONTROL_MARK_COLOR, B_NAVIGATION_BASE_COLOR, B_NAVIGATION_PULSE_COLOR, B_SHINE_COLOR,
		B_SHADOW_COLOR, B_LINK_TEXT_COLOR, B_LINK_HOVER_COLOR, B_LINK_VISITED_COLOR,
		B_LINK_ACTIVE_COLOR, B_MENU_BACKGROUND_COLOR, B_MENU_SELECTED_BACKGROUND_COLOR,
		B_MENU_ITEM_TEXT_COLOR, B_MENU_SELECTED_ITEM_TEXT_COLOR, B_MENU_SELECTED_BORDER_COLOR,
		B_LIST_BACKGROUND_COLOR, B_LIST_SELECTED_BACKGROUND_COLOR, B_LIST_ITEM_TEXT_COLOR,
		B_LIST_SELECTED_ITEM_TEXT_COLOR, B_SCROLL_BAR_THUMB_COLOR, B_TOOL_TIP_BACKGROUND_COLOR,
		B_TOOL_TIP_TEXT_COLOR, B_STATUS_BAR_COLOR, B_SUCCESS_COLOR, B_FAILURE_COLOR,
		B_WINDOW_TAB_COLOR, B_WINDOW_TEXT_COLOR, B_WINDOW_INACTIVE_TAB_COLOR,
		B_WINDOW_INACTIVE_TEXT_COLOR, B_WINDOW_BORDER_COLOR, B_WINDOW_INACTIVE_BORDER_COLOR};

	BMessage colors;
	for (size_t i = 0; i < sizeof(kWhich) / sizeof(kWhich[0]); i++)
		colors.AddColor(ui_color_name(kWhich[i]), BPrivate::GetSystemColor(kWhich[i], false));
	set_ui_colors(&colors);
	RestoreTerminalLook();
	return B_OK;
}

}	// namespace Nocturne
