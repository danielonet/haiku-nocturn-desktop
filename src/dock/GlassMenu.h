/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef GLASS_MENU_H
#define GLASS_MENU_H


// A menu as a glass panel, for the menus of the top bar and the dock. It takes the items of an
// ordinary BMenu, so the code that builds the menu and handles the answer stays as it is.
// A submenu shows as a small heading with its items under it, or when nested is true as a row
// that pops out a second glass panel to its side.

#include <ctype.h>
#include <vector>

#include <AutoLocker.h>
#include <Font.h>
#include <Locker.h>
#include <Menu.h>
#include <MenuItem.h>
#include <MessageRunner.h>
#include <Messenger.h>
#include <OS.h>
#include <Region.h>
#include <Screen.h>
#include <SeparatorItem.h>
#include <String.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"
#include "NocturneLog.h"


namespace {

const float kGlassMenuRow = 28;
const float kGlassMenuHeading = 30;
const float kGlassMenuSeparator = 9;
const float kGlassMenuPadding = 6;
const float kGlassMenuMinimumWidth = 230;

const uint32 kMessageGlassChoice = 'glch';
const uint32 kMessageGlassHover = 'ghov';
const uint32 kMessageGlassCheck = 'gchk';


struct GlassMenuRow {
	BString label;
	BMenuItem* item;
	BMenu* submenu;
	bool separator;
	bool heading;
	bool checked;
	bool enabled;
	BRect frame;
};


void
AddGlassMenuRows(BMenu* menu, std::vector<GlassMenuRow>& rows, bool nested)
{
	for (int32 i = 0; i < menu->CountItems(); i++) {
		BMenuItem* item = menu->ItemAt(i);
		GlassMenuRow row;
		row.item = item;
		row.submenu = NULL;
		row.separator = dynamic_cast<BSeparatorItem*>(item) != NULL;
		row.heading = false;
		row.checked = item->IsMarked();
		row.enabled = item->IsEnabled();
		row.label = item->Label() != NULL ? item->Label() : "";
		if (item->Submenu() != NULL && nested) {
			row.submenu = item->Submenu();
			rows.push_back(row);
			continue;
		}
		if (item->Submenu() != NULL) {
			row.heading = true;
			row.enabled = false;
			row.label.ToUpper();
			rows.push_back(row);
			AddGlassMenuRows(item->Submenu(), rows, false);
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
		fOpenRow(-1),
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
			if (static_cast<int32>(i) == fHover || static_cast<int32>(i) == fOpenRow) {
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
			if (row.submenu != NULL) {
				// the arrow of a row that pops out a panel
				SetPenSize(1.4f);
				float x = row.frame.right - 16;
				float y = floorf((row.frame.top + row.frame.bottom) / 2);
				StrokeLine(BPoint(x, y - 4), BPoint(x + 4, y));
				StrokeLine(BPoint(x + 4, y), BPoint(x, y + 4));
				SetPenSize(1);
			}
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
			// a row of the list decides which panel is open beside it
			if (hover >= 0) {
				BMessage message(kMessageGlassHover);
				message.AddInt32("index", hover);
				Window()->PostMessage(&message);
			}
		}
	}

	virtual void
	MouseDown(BPoint where)
	{
		int32 index = _RowAt(where);
		if (index >= 0 && fRows[index].submenu == NULL) {
			BMessage choice(kMessageGlassChoice);
			choice.AddInt32("index", index);
			Window()->PostMessage(&choice);
		}
	}

	// where a row's top edge is in the panel, with the list scrolled
	float
	RowTop(int32 index) const
	{
		return fRows[index].frame.top - fScroll;
	}

	void
	SetOpenRow(int32 index)
	{
		if (index != fOpenRow) {
			fOpenRow = index;
			Invalidate();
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
	int32 fOpenRow;
	BBitmap* fBackdrop;
	float fContentHeight;
	float fScroll;
};


// What the panels of one menu share: the answer, and who is still open. A menu with submenus is
// several windows. It closes when none of them is the active window any more.
class GlassMenuSession {
public:
	GlassMenuSession(sem_id done)
		:
		fLock("glass menu"),
		fDone(done),
		fResult(NULL),
		fCount(0),
		fActive(0)
	{
	}

	void
	Add(const BMessenger& window)
	{
		AutoLocker<BLocker> locker(fLock);
		fWindows.push_back(window);
		atomic_add(&fCount, 1);
	}

	// the last panel to go lets the caller of GoGlassMenu() return, so no panel is left that could
	// still touch the menu
	void
	WindowGone()
	{
		if (atomic_add(&fCount, -1) == 1)
			release_sem(fDone);
	}

	void
	CloseAll()
	{
		AutoLocker<BLocker> locker(fLock);
		for (size_t i = 0; i < fWindows.size(); i++)
			fWindows[i].SendMessage(B_QUIT_REQUESTED);
	}

	void
	Activated(bool active)
	{
		atomic_add(&fActive, active ? 1 : -1);
	}

	bool
	IsActive() const
	{
		return atomic_get(const_cast<int32*>(&fActive)) > 0;
	}

	void
	SetResult(BMenuItem* item)
	{
		fResult = item;
	}

	BMenuItem*
	Result() const
	{
		return fResult;
	}

private:
	BLocker fLock;
	sem_id fDone;
	BMenuItem* fResult;
	std::vector<BMessenger> fWindows;
	int32 fCount;
	int32 fActive;
};


float
GlassMenuWidth(const std::vector<GlassMenuRow>& rows)
{
	float widest = kGlassMenuMinimumWidth;
	for (size_t i = 0; i < rows.size(); i++)
		widest = std::max(widest, be_plain_font->StringWidth(rows[i].label.String()) + 30 + 22);
	return std::min(widest, 380.0f);
}


class GlassMenuWindow : public BWindow {
public:
	GlassMenuWindow(BRect frame, const std::vector<GlassMenuRow>& rows, BBitmap* backdrop,
		GlassMenuSession* session)
		:
		BWindow(frame, "Menu", B_NO_BORDER_WINDOW_LOOK, B_FLOATING_ALL_WINDOW_FEEL,
			B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS, B_ALL_WORKSPACES),
		fSession(session),
		fChildRow(-1),
		fIsActive(false),
		fCheck(NULL)
	{
		fView = new GlassMenuView(Bounds(), rows, backdrop);
		AddChild(fView);
		fSession->Add(BMessenger(this));
	}

	virtual ~GlassMenuWindow()
	{
		delete fCheck;
		fSession->WindowGone();
	}

	virtual bool
	QuitRequested()
	{
		fChild.SendMessage(B_QUIT_REQUESTED);
		if (fIsActive) {
			fIsActive = false;
			fSession->Activated(false);
		}
		return true;
	}

	virtual void
	WindowActivated(bool active)
	{
		fIsActive = active;
		fSession->Activated(active);
		if (!active) {
			// give the panel that is being opened beside this one time to take over
			BMessage check(kMessageGlassCheck);
			delete fCheck;
			fCheck = new BMessageRunner(BMessenger(this), &check, 120000, 1);
		}
	}

	virtual void
	MessageReceived(BMessage* message)
	{
		switch (message->what) {
			case kMessageGlassChoice:
			{
				int32 index;
				const GlassMenuRow* row = NULL;
				if (message->FindInt32("index", &index) == B_OK)
					row = fView->RowAt(index);
				if (row != NULL)
					fSession->SetResult(row->item);
				fSession->CloseAll();
				return;
			}

			case kMessageGlassHover:
			{
				int32 index;
				if (message->FindInt32("index", &index) == B_OK)
					_ShowSubmenu(index);
				return;
			}

			case kMessageGlassCheck:
				if (!fSession->IsActive())
					fSession->CloseAll();
				return;
		}
		BWindow::MessageReceived(message);
	}

	NOCTURNE_GUARDED_DISPATCH_TO(_Dispatch, "GlassMenuWindow")

	void
	_Dispatch(BMessage* message, BHandler* handler)
	{
		if (message->what == B_KEY_DOWN) {
			const char* bytes;
			if (message->FindString("bytes", &bytes) == B_OK && bytes[0] == B_ESCAPE) {
				fSession->CloseAll();
				return;
			}
		}
		BWindow::DispatchMessage(message, handler);
	}

private:
	// Shows the submenu of the row beside this panel, and closes the one of the row before.
	void
	_ShowSubmenu(int32 index)
	{
		if (index == fChildRow)
			return;
		if (fChildRow >= 0) {
			fChild.SendMessage(B_QUIT_REQUESTED);
			fChildRow = -1;
			fView->SetOpenRow(-1);
			// the panel that closes was the active one
			Activate();
		}
		const GlassMenuRow* row = fView->RowAt(index);
		if (row == NULL || row->submenu == NULL)
			return;

		std::vector<GlassMenuRow> rows;
		AddGlassMenuRows(row->submenu, rows, true);
		float width = GlassMenuWidth(rows);
		float height = GlassMenuView::Arrange(rows, width);

		BRect screen = BScreen().Frame();
		// a list that does not fit scrolls, between the top bar and the dock
		height = std::min(height, screen.Height() - 130);
		float top = Frame().top + fView->RowTop(index) - kGlassMenuPadding;
		top = std::max(40.0f, std::min(top, screen.bottom - 90 - height));
		float left = Frame().right - 3;
		if (left + width > screen.right - 8)
			left = Frame().left + 3 - width;
		BRect frame(left, top, left + width - 1, top + height - 1);

		BBitmap* backdrop = CaptureGlassBackdrop(frame, width, height);
		GlassMenuWindow* window = new GlassMenuWindow(frame, rows, backdrop, fSession);
		fChild = BMessenger(window);
		fChildRow = index;
		fView->SetOpenRow(index);
		window->Show();
	}

	GlassMenuView* fView;
	GlassMenuSession* fSession;
	BMessenger fChild;
	int32 fChildRow;
	bool fIsActive;
	BMessageRunner* fCheck;
};


// Shows the menu as a glass panel with its top edge at the point (its bottom edge when above is
// true) and its middle (or left edge, when centered is false) at x, and waits for the answer:
// the chosen item, or NULL when the panel was dismissed. Like BPopUpMenu::Go(), it returns when
// the menu is closed.
BMenuItem*
GoGlassMenu(BMenu* menu, BPoint where, bool centered, bool above = false, bool nested = false)
{
	std::vector<GlassMenuRow> rows;
	AddGlassMenuRows(menu, rows, nested);

	float width = GlassMenuWidth(rows);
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
	sem_id done = create_sem(0, "glass menu");
	GlassMenuSession session(done);
	GlassMenuWindow* window = new GlassMenuWindow(frame, rows, backdrop, &session);
	window->Show();
	while (acquire_sem(done) == B_INTERRUPTED)
		;
	delete_sem(done);
	return session.Result();
}

}	// namespace


#endif	// GLASS_MENU_H
