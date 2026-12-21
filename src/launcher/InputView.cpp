/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InputView.h"

#include <Font.h>
#include <InterfaceDefs.h>
#include <SupportDefs.h>
#include <TextView.h>

#include "LauncherColors.h"
#include "LauncherWindow.h"


InputView::InputView(BRect frame, LauncherWindow* owner)
	:
	BTextView(frame, "query", BRect(0, 0, frame.Width(), frame.Height()), B_FOLLOW_LEFT_RIGHT,
		B_WILL_DRAW),
	fOwner(owner)
{
	BFont font(be_plain_font);
	font.SetSize(22);
	SetFontAndColor(&font);
	// the search field is the one solid part of the glass: a text view cannot be see-through
	SetViewColor(FieldColor());
	SetLowColor(FieldColor());
	SetHighUIColor(B_MENU_ITEM_TEXT_COLOR);
	MakeResizable(false);
	SetWordWrap(false);
}


void
InputView::InsertText(const char* text, int32 length, int32 offset, const text_run_array* runs)
{
	// single line
	if (length > 0 && memchr(text, '\n', length) != NULL)
		return;
	BTextView::InsertText(text, length, offset, runs);
	fOwner->QueryChanged();
}


void
InputView::DeleteText(int32 start, int32 finish)
{
	BTextView::DeleteText(start, finish);
	fOwner->QueryChanged();
}
