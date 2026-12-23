/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PathBarView.h"

#include <Font.h>
#include <Message.h>
#include <TextView.h>
#include <Volume.h>
#include <VolumeRoster.h>
#include <Window.h>

#include "FilesDefs.h"
#include "FilesLogic.h"
#include "NocturneDrawing.h"

using Nocturne::MixColor;


static const float kButtonSize = 30;
static const float kMargin = 14;
static const float kSearchWidth = 190;
static const float kTrailHeight = 30;


PathBarView::PathBarView()
	:
	BView("toolbar", B_WILL_DRAW | B_FRAME_EVENTS),
	fCanBack(false),
	fCanForward(false),
	fListMode(false),
	fSearch(NULL)
{
	SetViewColor(B_TRANSPARENT_COLOR);
	SetExplicitMinSize(BSize(520, kToolbarHeight));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, kToolbarHeight));
	SetExplicitPreferredSize(BSize(B_SIZE_UNSET, kToolbarHeight));

	fSearch = new BTextControl("search", NULL, "", new BMessage(kMsgFilter));
	fSearch->SetModificationMessage(new BMessage(kMsgFilter));
	AddChild(fSearch);
}


void
PathBarView::AttachedToWindow()
{
	BView::AttachedToWindow();
	fSearch->SetTarget(Window());
	_Layout();
}


void
PathBarView::FrameResized(float width, float height)
{
	BView::FrameResized(width, height);
	_Layout();
	Invalidate();
}


void
PathBarView::_Layout()
{
	BRect bounds = Bounds();
	float top = floorf((bounds.Height() + 1 - kButtonSize) / 2);

	float x = kMargin;
	for (int32 i = kBackButton; i <= kUpButton; i++) {
		fButtons[i].Set(x, top, x + kButtonSize - 1, top + kButtonSize - 1);
		x += kButtonSize + 2;
	}
	float trailLeft = x + 8;

	// from the right: the search field with its magnifier, then the two view buttons
	float searchRight = bounds.right - kMargin;
	float searchLeft = searchRight - kSearchWidth;
	float searchHeight = fSearch->PreferredSize().height;
	fSearch->MoveTo(searchLeft + 22, floorf((bounds.Height() + 1 - searchHeight) / 2));
	fSearch->ResizeTo(kSearchWidth - 22, searchHeight);
	fSearchIcon.Set(searchLeft, top, searchLeft + 20, top + kButtonSize - 1);

	float modeRight = searchLeft - 18;
	fButtons[kListModeButton].Set(modeRight - 36, top, modeRight, top + kButtonSize - 1);
	fButtons[kIconModeButton].Set(modeRight - 72, top, modeRight - 37, top + kButtonSize - 1);

	float trailTop = floorf((bounds.Height() + 1 - kTrailHeight) / 2);
	fTrail.Set(trailLeft, trailTop, fButtons[kIconModeButton].left - 16,
		trailTop + kTrailHeight - 1);
}


void
PathBarView::SetPath(const char* path)
{
	if (fPath == path)
		return;
	fPath = path;
	Invalidate();
}


void
PathBarView::SetState(bool canBack, bool canForward, bool listMode)
{
	if (canBack == fCanBack && canForward == fCanForward && listMode == fListMode)
		return;
	fCanBack = canBack;
	fCanForward = canForward;
	fListMode = listMode;
	Invalidate();
}


void
PathBarView::ClearSearch()
{
	if (fSearch->Text()[0] == '\0')
		return;
	fSearch->SetText("");
}


const char*
PathBarView::SearchText() const
{
	return fSearch->Text();
}


BString
PathBarView::_LabelFor(size_t part, const std::vector<BString>& parts) const
{
	// the boot volume goes by its name, "Haiku", not by "boot"
	if (part == 0 && parts[0] == "boot") {
		BVolumeRoster roster;
		BVolume volume;
		char name[B_FILE_NAME_LENGTH];
		if (roster.GetBootVolume(&volume) == B_OK && volume.GetName(name) == B_OK)
			return BString(name);
	}
	return parts[part];
}


void
PathBarView::_DrawButton(Button button, bool enabled, bool active)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	BRect frame = fButtons[button];

	rgb_color ink = enabled ? text : MixColor(text, panel, 65);
	if (active) {
		SetHighColor(MixColor(panel, accent, 24));
		FillRoundRect(frame, 6, 6);
		SetHighColor(accent);
		StrokeRoundRect(frame.InsetByCopy(0.5f, 0.5f), 6, 6);
		ink = accent;
	}
	SetHighColor(ink);
	SetPenSize(2);
	SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);
	float cx = floorf((frame.left + frame.right) / 2) + 0.5f;
	float cy = floorf((frame.top + frame.bottom) / 2) + 0.5f;

	switch (button) {
		case kBackButton:
			StrokeLine(BPoint(cx + 3, cy - 6), BPoint(cx - 3, cy));
			StrokeLine(BPoint(cx - 3, cy), BPoint(cx + 3, cy + 6));
			break;
		case kForwardButton:
			StrokeLine(BPoint(cx - 3, cy - 6), BPoint(cx + 3, cy));
			StrokeLine(BPoint(cx + 3, cy), BPoint(cx - 3, cy + 6));
			break;
		case kUpButton:
			StrokeLine(BPoint(cx - 6, cy + 1), BPoint(cx, cy - 5));
			StrokeLine(BPoint(cx, cy - 5), BPoint(cx + 6, cy + 1));
			StrokeLine(BPoint(cx, cy - 5), BPoint(cx, cy + 6));
			break;
		case kIconModeButton:
			SetPenSize(1);
			for (int32 row = 0; row < 2; row++) {
				for (int32 column = 0; column < 2; column++) {
					BRect cell(cx - 6 + column * 7, cy - 6 + row * 7, cx - 2 + column * 7,
						cy - 2 + row * 7);
					FillRoundRect(cell, 1, 1);
				}
			}
			break;
		case kListModeButton:
			SetPenSize(1);
			for (int32 row = 0; row < 3; row++) {
				float y = cy - 6 + row * 5;
				FillRect(BRect(cx - 7, y, cx - 5, y + 2));
				FillRect(BRect(cx - 2, y, cx + 7, y + 2));
			}
			break;
		case kButtonCount:
			break;
	}
	SetPenSize(1);
	SetLineMode(B_BUTT_CAP, B_MITER_JOIN);
}


void
PathBarView::_DrawTrail(BRect area)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);

	SetHighColor(MixColor(panel, ui_color(B_LIST_BACKGROUND_COLOR), 70));
	FillRoundRect(area, 8, 8);
	SetHighColor(MixColor(panel, text, 16));
	StrokeRoundRect(area.InsetByCopy(0.5f, 0.5f), 8, 8);

	std::vector<BString> parts;
	SplitPath(fPath.String(), parts);
	fSegments.clear();
	fSegmentPaths.clear();
	if (parts.empty())
		return;

	BFont plain(be_plain_font);
	BFont bold(be_bold_font);
	bold.SetSize(plain.Size());
	font_height height;
	plain.GetHeight(&height);
	float baseline = area.top + floorf((area.Height() + 1 + height.ascent - height.descent) / 2);

	// from the end, as many names as fit; an ellipsis stands for the rest
	std::vector<BString> labels;
	for (size_t i = 0; i < parts.size(); i++)
		labels.push_back(_LabelFor(i, parts));
	const float kSeparator = 22;
	float room = area.Width() - 24;
	size_t first = parts.size();
	float used = 0;
	while (first > 0) {
		const BFont& font = first == parts.size() ? bold : plain;
		float width = font.StringWidth(labels[first - 1].String()) + (used > 0 ? kSeparator : 0);
		if (used + width > room && first < parts.size())
			break;
		used += width;
		first--;
	}

	float x = area.left + 14;
	if (first > 0) {
		SetFont(&plain);
		SetHighColor(MixColor(text, panel, 40));
		DrawString("...", BPoint(x, baseline));
		x += plain.StringWidth("...") + kSeparator;
	}
	for (size_t i = first; i < parts.size(); i++) {
		bool last = i + 1 == parts.size();
		const BFont& font = last ? bold : plain;
		SetFont(&font);
		SetHighColor(last ? text : MixColor(text, panel, 35));
		BString label(labels[i]);
		float width = font.StringWidth(label.String());
		DrawString(label.String(), BPoint(x, baseline));
		fSegments.push_back(BRect(x - 4, area.top, x + width + 4, area.bottom));
		fSegmentPaths.push_back(JoinPath(parts, i + 1));
		x += width;
		if (!last) {
			SetHighColor(MixColor(text, panel, 60));
			SetPenSize(1.5f);
			float cx = x + kSeparator / 2;
			float cy = baseline - 4;
			StrokeLine(BPoint(cx - 2, cy - 4), BPoint(cx + 2, cy));
			StrokeLine(BPoint(cx + 2, cy), BPoint(cx - 2, cy + 4));
			SetPenSize(1);
			x += kSeparator;
		}
	}
	SetFont(be_plain_font);
}


void
PathBarView::Draw(BRect updateRect)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	BRect bounds = Bounds();

	SetHighColor(panel);
	FillRect(updateRect);
	SetHighColor(MixColor(panel, text, 18));
	StrokeLine(BPoint(bounds.left, bounds.bottom), BPoint(bounds.right, bounds.bottom));

	SetDrawingMode(B_OP_ALPHA);
	SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	_DrawButton(kBackButton, fCanBack, false);
	_DrawButton(kForwardButton, fCanForward, false);
	_DrawButton(kUpButton, fPath != "/", false);
	_DrawTrail(fTrail);
	_DrawButton(kIconModeButton, true, !fListMode);
	_DrawButton(kListModeButton, true, fListMode);

	// a magnifier in front of the search field
	SetHighColor(MixColor(text, panel, 50));
	SetPenSize(1.5f);
	float cx = fSearchIcon.left + 9;
	float cy = floorf((fSearchIcon.top + fSearchIcon.bottom) / 2) - 1;
	StrokeEllipse(BPoint(cx, cy), 4.5f, 4.5f);
	StrokeLine(BPoint(cx + 3.5f, cy + 3.5f), BPoint(cx + 7, cy + 7));
	SetPenSize(1);
	SetDrawingMode(B_OP_COPY);
}


void
PathBarView::MouseDown(BPoint where)
{
	for (size_t i = 0; i < fSegments.size(); i++) {
		if (fSegments[i].Contains(where)) {
			BMessage go(kMsgGoTo);
			go.AddString("path", fSegmentPaths[i]);
			Window()->PostMessage(&go);
			return;
		}
	}
	if (fButtons[kBackButton].Contains(where) && fCanBack)
		Window()->PostMessage(kMsgBack);
	else if (fButtons[kForwardButton].Contains(where) && fCanForward)
		Window()->PostMessage(kMsgForward);
	else if (fButtons[kUpButton].Contains(where))
		Window()->PostMessage(kMsgUp);
	else if (fButtons[kIconModeButton].Contains(where))
		Window()->PostMessage(kMsgModeIcon);
	else if (fButtons[kListModeButton].Contains(where))
		Window()->PostMessage(kMsgModeList);
}
