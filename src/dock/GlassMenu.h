/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef GLASS_MENU_H
#define GLASS_MENU_H


// A menu as a glass panel, for the clock and weather items of the top bar. It takes the items
// of an ordinary BMenu, so the code that builds the menu and handles the answer stays as it is.
// A submenu shows as a small heading with its items under it.

#include <ctype.h>
#include <vector>

#include <Font.h>
#include <Menu.h>
#include <MenuItem.h>
#include <OS.h>
#include <Region.h>
#include <Screen.h>
#include <SeparatorItem.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"


namespace {

const float kGlassMenuRow = 28;
const float kGlassMenuHeading = 30;
const float kGlassMenuSeparator = 9;
const float kGlassMenuPadding = 6;
const float kGlassMenuMinimumWidth = 230;


struct GlassMenuRow {
	BString label;
	BMenuItem* item;
	bool separator;
	bool heading;
	bool checked;
	bool enabled;
	BRect frame;
};


void
AddGlassMenuRows(BMenu* menu, std::vector<GlassMenuRow>& rows)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		GlassMenuRow row;
		row.item = item;
		row.separator = dynamic_cast<BSeparatorItem*>(item) != NULL;
		row.heading = false;
		row.checked = item->IsMarked();
		row.enabled = item->IsEnabled();
		row.label = item->Label() != NULL ? item->Label() : "";
		if (item->Submenu() != NULL) {
			row.heading = true;
			row.enabled = false;
			row.label.ToUpper();
			rows.push_back(row);
			AddGlassMenuRows(item->Submenu(), rows);
			continue;
		}
		rows.push_back(row);
	}
}


class GlassMenuView : public BView {
public:
	GlassMenuView(BRect frame, const std::vector<GlassMenuRow>& rows, BBitmap* backdrop)
		:
		BView(frame, "glassmenu", B_FOLLOW_ALL, B_WILL_DRAW),
		fRows(rows),
		fHover(-1),
		fBackdrop(backdrop),
		fContentHeight(0),
		fScroll(0)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		if (!fRows.empty())
			fContentHeight = fRows.back().frame.bottom + 1 + kGlassMenuPadding;
		// a long list opens with the checked row in sight
		for (size_t i = 0; i < fRows.size(); i++) {
			if (fRows[i].checked) {
				fScroll = fRows[i].frame.top - frame.Height() / 2;
				break;
			}
		}
		_ClampScroll();
	}

	virtual ~GlassMenuView()
	{
		delete fBackdrop;
	}

	// the rows' frames for a width, and the height they need
	static float
	Arrange(std::vector<GlassMenuRow>& rows, float width)
	{
		float top = kGlassMenuPadding;
		for (size_t i = 0; i < rows.size(); i++) {
			float height = rows[i].separator
				? kGlassMenuSeparator : (rows[i].heading ? kGlassMenuHeading : kGlassMenuRow);
			rows[i].frame = BRect(kGlassMenuPadding, top, width - 1 - kGlassMenuPadding,
				top + height - 1);
			top += height;
		}
		return top + kGlassMenuPadding;
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
		rgb_color quiet = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
		DrawGlassPanel(this, fBackdrop, panel);

		// the rows scroll inside the panel's edge
		BRegion inside(Bounds().InsetByCopy(0, kGlassMenuPadding));
		ConstrainClippingRegion(&inside);
		SetOrigin(0, -fScroll);
		for (size_t i = 0; i < fRows.size(); i++) {
			const GlassMenuRow& row = fRows[i];
			if (row.separator) {
				SetHighColor(text.red, text.green, text.blue, 44);
				float y = floorf((row.frame.top + row.frame.bottom) / 2);
				StrokeLine(BPoint(row.frame.left + 6, y), BPoint(row.frame.right - 6, y));
				continue;
			}
			if (static_cast<int32>(i) == fHover) {
				SetHighColor(text.red, text.green, text.blue, 34);
				FillRoundRect(row.frame, 8, 8);
			}
			if (row.heading) {
				BFont small(be_plain_font);
				small.SetSize(11);
				SetFont(&small);
				SetHighColor(quiet);
				DrawString(row.label.String(), BPoint(row.frame.left + 14, row.frame.bottom - 6));
				SetFont(be_plain_font);
				continue;
			}
			if (row.checked) {
				SetHighColor(accent);
				SetPenSize(1.6f);
				float x = row.frame.left + 12;
				float y = floorf((row.frame.top + row.frame.bottom) / 2);
				StrokeLine(BPoint(x, y), BPoint(x + 3, y + 4));
				StrokeLine(BPoint(x + 3, y + 4), BPoint(x + 10, y - 4));
				SetPenSize(1);
			}
			SetHighColor(row.enabled ? text : quiet);
			font_height metrics;
			be_plain_font->GetHeight(&metrics);
			float baseline = row.frame.top
				+ floorf((row.frame.Height() + 1 - (metrics.ascent + metrics.descent)) / 2)
				+ metrics.ascent;
			DrawString(row.label.String(), BPoint(row.frame.left + 30, baseline));
		}
		SetOrigin(0, 0);
		ConstrainClippingRegion(NULL);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		float delta;
		if (message->what == B_MOUSE_WHEEL_CHANGED
			&& message->FindFloat("be:wheel_delta_y", &delta) == B_OK) {
			fScroll += delta * kGlassMenuRow;
			_ClampScroll();
			Invalidate();
			return;
		}
		BView::MessageReceived(message);
	}

	virtual void
	MouseMoved(BPoint where, uint32, const BMessage*)
	{
		int32 hover = _RowAt(where);
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		int32 index = _RowAt(where);
		if (index >= 0) {
			BMessage choice('glch');
			choice.AddInt32("index", index);
			Window()->PostMessage(&choice);
		}
	}

	const GlassMenuRow* RowAt(int32 index) const
	{
		return index >= 0 && index < static_cast<int32>(fRows.size()) ? &fRows[index] : NULL;
	}

private:
	void
	_ClampScroll()
	{
		fScroll = std::max(0.0f, std::min(fScroll, fContentHeight - Bounds().Height() - 1));
	}

	int32
	_RowAt(BPoint where) const
	{
		where.y += fScroll;
		for (size_t i = 0; i < fRows.size(); i++) {
			if (!fRows[i].separator && !fRows[i].heading && fRows[i].enabled
				&& fRows[i].frame.Contains(where))
				return static_cast<int32>(i);
		}
		return -1;
	}

	std::vector<GlassMenuRow> fRows;
	int32 fHover;
	BBitmap* fBackdrop;
	float fContentHeight;
	float fScroll;
};


class GlassMenuWindow : public BWindow {
public:
	GlassMenuWindow(BRect frame, const std::vector<GlassMenuRow>& rows, BBitmap* backdrop,
		BMenuItem** result, sem_id done)
		:
		BWindow(frame, "Menu", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
		fResult(result),
		fDone(done)
	{
		fView = new GlassMenuView(Bounds(), rows, backdrop);
		AddChild(fView);
	}

	virtual bool
	QuitRequested()
	{
		release_sem(fDone);
		return true;
	}

	virtual void
	WindowActivated(bool active)
	{
		if (!active)
			PostMessage(B_QUIT_REQUESTED);
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		if (message->what == 'glch') {
			int32 index;
			const GlassMenuRow* row = NULL;
			if (message->FindInt32("index", &index) == B_OK)
				row = fView->RowAt(index);
			if (row != NULL)
				*fResult = row->item;
			PostMessage(B_QUIT_REQUESTED);
			return;
		}
		BWindow::MessageReceived(message);
	}

	virtual void
	DispatchMessage(BMessage* message, BHandler* handler)
	{
		if (message->what == B_KEY_DOWN) {
			const char* bytes;
			if (message->FindString("bytes", &bytes) == B_OK && bytes[0] == B_ESCAPE) {
				PostMessage(B_QUIT_REQUESTED);
				return;
			}
		}
		BWindow::DispatchMessage(message, handler);
	}

private:
	GlassMenuView* fView;
	BMenuItem** fResult;
	sem_id fDone;
};


// Shows the menu as a glass panel with its top edge at the point (its bottom edge when above is
// true) and its middle (or left edge, when centered is false) at x, and waits for the answer:
// the chosen item, or NULL when the panel was dismissed. Like BPopUpMenu::Go(), it returns when
// the menu is closed.
BMenuItem*
GoGlassMenu(BMenu* menu, BPoint where, bool centered, bool above = false)
{
	std::vector<GlassMenuRow> rows;
	AddGlassMenuRows(menu, rows);

	float widest = kGlassMenuMinimumWidth;
	for (size_t i = 0; i < rows.size(); i++)
		widest = std::max(widest, be_plain_font->StringWidth(rows[i].label.String()) + 30 + 22);
	float width = std::min(widest, 380.0f);
	float height = GlassMenuView::Arrange(rows, width);

	BRect screen = BScreen().Frame();
	// a list that does not fit scrolls: below the point it stops above the dock, above the point
	// it stops under the top bar
	height = std::min(height,
		above ? where.y - 40 : screen.bottom - where.y - 90);
	float left = centered ? where.x - floorf(width / 2) : where.x;
	left = std::max(screen.left + 8, std::min(left, screen.right - width - 8));
	float top = above ? where.y - height : where.y;
	BRect frame(left, top, left + width - 1, top + height - 1);

	// the panel is not shown yet, so the screen behind it can be copied now
	BBitmap* backdrop = CaptureGlassBackdrop(frame, width);
	BMenuItem* result = NULL;
	sem_id done = create_sem(0, "glass menu");
	GlassMenuWindow* window = new GlassMenuWindow(frame, rows, backdrop, &result, done);
	window->Show();
	while (acquire_sem(done) == B_INTERRUPTED)
		;
	delete_sem(done);
	return result;
}

}	// namespace


#endif	// GLASS_MENU_H
