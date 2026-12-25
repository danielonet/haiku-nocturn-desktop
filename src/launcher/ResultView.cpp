/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ResultView.h"

#include <string.h>

#include <Bitmap.h>
#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <ObjectList.h>
#include <Path.h>
#include <Roster.h>
#include <SupportDefs.h>
#include <View.h>
#include <Window.h>

#include "GlassPanel.h"
#include "HandbookWindow.h"
#include "LauncherActions.h"
#include "LauncherWindow.h"
#include "NocturneOpen.h"


void
ResultView::SetGroupFilter(int32 group)
{
	fFilter = group;
	Rebuild();
}


bool
ResultView::IsEmpty() const
{
	return fRowCount == 0;
}


bool
ResultView::IsSearching() const
{
	return fSearching;
}


ResultView::ResultView(LauncherWindow* owner)
	:
	BView(BRect(0, 0, kWidth - 1, 100), "results", B_FOLLOW_ALL, B_WILL_DRAW),
	fOwner(owner),
	fAll(20),
	fShown(20),
	fRows(NULL),
	fRowCount(0),
	fSelected(0),
	fFilter(-1),
	fSearching(false),
	fMaxHeight(0)
{
	// the view paints the glass itself, see Draw()
	SetViewColor(B_TRANSPARENT_COLOR);
}


ResultView::~ResultView()
{
	delete[] fRows;
}


void
ResultView::SetSearching(bool searching)
{
	if (fSearching == searching)
		return;
	fSearching = searching;
	Invalidate();
}


void
ResultView::SetResults(const BObjectList<Result, true>& results, const char* queryText)
{
	fAll.MakeEmpty();
	for (int32 i = 0; i < results.CountItems(); i++) {
		Result* r = results.ItemAt(i);
		Result* copy = new Result(*r);
		copy->icon = r->icon != NULL ? new BBitmap(r->icon) : NULL;
		fAll.AddItem(copy);
	}
	fFooter = "";
	fQueryText = queryText;
	if (queryText[0] != '\0')
		fFooter << "BFS  (name==\"*" << queryText << "*\")";
	Rebuild();
}


void
ResultView::Rebuild()
{
	fShown.MakeEmpty();
	delete[] fRows;
	fRows = new Row[fAll.CountItems() + kGroupCount + 1];
	fRowCount = 0;
	for (int32 g = 0; g < kGroupCount; g++) {
		if (fFilter >= 0 && g != fFilter)
			continue;
		bool any = false;
		int32 count = 0;
		for (int32 i = 0; i < fAll.CountItems(); i++) {
			Result* r = fAll.ItemAt(i);
			if (r->group != g || count >= kMaxPerGroup)
				continue;
			if (!any) {
				fRows[fRowCount].header = true;
				fRows[fRowCount].group = (Group)g;
				fRows[fRowCount++].result = -1;
				any = true;
			}
			fShown.AddItem(r);
			fRows[fRowCount].header = false;
			fRows[fRowCount].group = (Group)g;
			fRows[fRowCount++].result = fShown.CountItems() - 1;
			count++;
		}
	}
	// rows that would not fit are left out from the end, with a header that is left alone
	while (fMaxHeight > 0 && PreferredHeight() > fMaxHeight && fShown.CountItems() > 1) {
		fShown.RemoveItemAt(fShown.CountItems() - 1);
		fRowCount--;
		if (fRows[fRowCount - 1].header)
			fRowCount--;
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	if (Window() != NULL && Window()->LockLooper()) {
		Invalidate();
		Window()->UnlockLooper();
	}
}


float
ResultView::PreferredHeight() const
{
	float h = 0;
	for (int32 i = 0; i < fRowCount; i++)
		h += fRows[i].header ? kHeaderHeight : kRowHeight;
	return h + 12;
}


void
ResultView::SetMaxHeight(float height)
{
	fMaxHeight = height;
}


void
ResultView::Draw(BRect update)
{
	rgb_color text = ui_color(B_MENU_ITEM_TEXT_COLOR);
	rgb_color dim = tint_color(text, text.IsLight() ? B_DARKEN_2_TINT : B_LIGHTEN_2_TINT);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	BFont small(be_plain_font);
	small.SetSize(11);
	BFont title(be_plain_font);
	title.SetSize(14);
	BFont sub(be_plain_font);
	sub.SetSize(12);
	font_height fh;

	DrawGlassBase(this, fOwner->Backdrop(), ui_color(B_MENU_BACKGROUND_COLOR));

	float y = 6;
	for (int32 i = 0; i < fRowCount; i++) {
		if (fRows[i].header) {
			SetHighColor(dim);
			SetFont(&small);
			DrawString(kGroupTitles[fRows[i].group], BPoint(22, y + 15));
			y += kHeaderHeight;
			continue;
		}
		Result* r = fShown.ItemAt(fRows[i].result);
		BRect row(0, y, Bounds().right, y + kRowHeight - 1);
		if (i == fSelected) {
			SetHighColor(text.red, text.green, text.blue, 30);
			FillRoundRect(row.InsetByCopy(8, 1), 10, 10);
			SetHighColor(accent);
			FillRoundRect(BRect(row.left + 8, row.top + 9, row.left + 10, row.bottom - 9), 1, 1);
		}
		// the icon in a soft white box, as in the dock
		BRect tileRect(22, y + 5, 22 + 39, y + 44);
		SetHighColor(255, 255, 255, 40);
		FillRoundRect(tileRect, 11, 11);
		SetHighColor(255, 255, 255, 87);
		StrokeRoundRect(tileRect.InsetByCopy(0.5f, 0.5f), 11, 11);
		if (r->icon != NULL) {
			DrawBitmap(r->icon, BPoint(tileRect.left + 4, tileRect.top + 4));
		} else {
			SetHighColor(text);
			SetFont(&title);
			BString letter;
			letter << r->title.ByteAt(0);
			letter.ToUpper();
			DrawString(letter.String(), BPoint(tileRect.left + 14, tileRect.top + 26));
		}
		SetHighColor(text);
		SetFont(&title);
		BString t(r->title);
		TruncateString(&t, B_TRUNCATE_END, row.Width() - 160);
		DrawString(t.String(), BPoint(74, y + 21));
		SetHighColor(dim);
		SetFont(&sub);
		BString s(r->subtitle);
		TruncateString(&s, B_TRUNCATE_END, row.Width() - 160);
		DrawString(s.String(), BPoint(74, y + 39));
		if (i == fSelected) {
			SetFont(&small);
			SetHighColor(dim);
			DrawString("open", BPoint(row.right - 52, y + 28));
		}
		y += kRowHeight;
	}
	if (fRowCount == 0) {
		SetHighColor(dim);
		SetFont(&sub);
		DrawString(
			fSearching ? "Searching\xE2\x80\xA6" : "Type to search apps, mail, people and files.",
			BPoint(22, 30));
	} else if (fSearching) {
		// results of the earlier text are still shown while the new search runs
		SetHighColor(dim);
		SetFont(&small);
		DrawString("Searching\xE2\x80\xA6", BPoint(Bounds().right - 90, 15));
	}
	(void)fh;
}


BRect
ResultView::RowRect(int32 index, int32*) const
{
	float y = 6;
	for (int32 i = 0; i < index; i++)
		y += fRows[i].header ? kHeaderHeight : kRowHeight;
	return BRect(0, y, Bounds().right, y + (fRows[index].header ? kHeaderHeight : kRowHeight) - 1);
}


void
ResultView::MouseMoved(BPoint where, uint32, const BMessage*)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			if (i != fSelected) {
				fSelected = i;
				Invalidate();
			}
			return;
		}
	}
}


void
ResultView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < fRowCount; i++) {
		if (!fRows[i].header && RowRect(i, NULL).Contains(where)) {
			fSelected = i;
			OpenSelected();
			return;
		}
	}
}


void
ResultView::Move(int32 delta)
{
	if (fRowCount == 0)
		return;
	int32 i = fSelected;
	do {
		i += delta;
		if (i < 0 || i >= fRowCount)
			return;
	} while (fRows[i].header);
	fSelected = i;
	Invalidate();
}


void
ResultView::SelectNextGroup()
{
	if (fRowCount == 0)
		return;
	Group current = fRows[fSelected].group;
	for (int32 i = fSelected + 1; i < fRowCount; i++) {
		if (!fRows[i].header && fRows[i].group != current) {
			fSelected = i;
			Invalidate();
			return;
		}
	}
	fSelected = 0;
	while (fSelected < fRowCount && fRows[fSelected].header)
		fSelected++;
	Invalidate();
}


void
ResultView::OpenSelected()
{
	if (fSelected < 0 || fSelected >= fRowCount || fRows[fSelected].header)
		return;
	Result* r = fShown.ItemAt(fRows[fSelected].result);
	if (r == NULL)
		return;
	fOwner->Close();
	if (r->group == kHandbook) {
		BPath path(&r->ref);
		HandbookWindow::OpenPage(path.Path(), fQueryText.String());
		return;
	}
	if (r->action >= 0) {
		const Action& a = kActions[r->action];
		if (a.signature != NULL)
			be_roster->Launch(a.signature);
		else if (strcmp(a.path, "restart") == 0)
			system("shutdown -r &");
		else if (strcmp(a.path, "shutdown") == 0)
			system("shutdown &");
		else {
			entry_ref ref;
			if (get_ref_for_path(a.path, &ref) == B_OK)
				Nocturne::OpenRef(ref);
		}
		return;
	}
	Nocturne::OpenRef(r->ref);
}
