/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PrinterView.h"

#include <math.h>

#include <algorithm>

#include <InterfaceDefs.h>
#include <Window.h>

#include "GlassPanel.h"
#include "TopBarGlyphs.h"


// the measures of the Bluetooth panel
static const float kHeaderHeight = 74;
static const float kTitleHeight = 28;
static const float kRowHeight = 44;
static const float kDriverRowHeight = 30;
static const float kCardHeight = 100;
static const float kStatusHeight = 22;
static const float kLinkHeight = 44;
static const float kRemoveWidth = 76;
static const int32 kMaxPrinters = 4;
static const int32 kMaxFound = 4;
static const int32 kMaxDrivers = 8;


static rgb_color
Blend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}


PrinterView::PrinterView(BRect frame)
	:
	BView(frame, "printers", B_FOLLOW_ALL, B_WILL_DRAW | B_FRAME_EVENTS),
	fHoverWhat(0),
	fHoverIndex(-1),
	fSpin(0),
	fBackdrop(NULL)
{
	fPrinterList.first = 0;
	fFoundList.first = 0;
	fDriverList.first = 0;
	SetViewColor(B_TRANSPARENT_COLOR);
}


PrinterView::~PrinterView()
{
	delete fBackdrop;
}


void
PrinterView::SetBackdrop(BBitmap* backdrop)
{
	delete fBackdrop;
	fBackdrop = backdrop;
	Invalidate();
}


void
PrinterView::SetContent(const PrinterPanelContent& content)
{
	if (content.mode != fContent.mode)
		fDriverList.first = 0;
	fContent = content;
	_Limit(fPrinterList, fContent.printers.size(), kMaxPrinters);
	_Limit(fFoundList, fContent.found.size(), kMaxFound);
	_Limit(fDriverList, fContent.drivers.size(), kMaxDrivers);
	Invalidate();
}


void
PrinterView::Spin()
{
	fSpin = (fSpin + 40) % 360;
	if (fContent.searching || fContent.mode == kPrinterPanelBusy)
		Invalidate();
}


float
PrinterView::PreferredHeight() const
{
	float height = kHeaderHeight + 1;
	switch (fContent.mode) {
		case kPrinterPanelList:
			height += kTitleHeight
				+ std::max<int32>(1, _Shown(fContent.printers.size(), kMaxPrinters)) * kRowHeight;
			height += 1 + kTitleHeight
				+ std::max<int32>(1, _Shown(fContent.found.size(), kMaxFound)) * kRowHeight;
			break;
		case kPrinterPanelDrivers:
			height += kTitleHeight + kRowHeight
				+ std::max<int32>(1, _Shown(fContent.drivers.size(), kMaxDrivers))
					* kDriverRowHeight;
			break;
		case kPrinterPanelBusy:
			height += kTitleHeight + kCardHeight;
			break;
	}
	if (fContent.status.Length() > 0)
		height += kStatusHeight;
	return height + 1 + kLinkHeight;
}


void
PrinterView::Draw(BRect)
{
	Colors colors;
	colors.panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	colors.text = ui_color(B_PANEL_TEXT_COLOR);
	colors.accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);
	colors.raised = Blend(colors.panel, colors.text, 0.08f);
	colors.line = Blend(colors.panel, colors.text, 0.16f);
	colors.quiet = Blend(colors.text, colors.panel, 0.45f);
	colors.faint = Blend(colors.text, colors.panel, 0.8f);
	BRect bounds = Bounds();
	if (fBackdrop != NULL) {
		// over the glass the boxes and lines are the text color, faint
		colors.raised = colors.text;
		colors.raised.alpha = 30;
		colors.line = colors.text;
		colors.line.alpha = 44;
		DrawGlassPanel(this, fBackdrop, colors.panel);
	} else {
		SetDrawingMode(B_OP_COPY);
		SetHighColor(colors.panel);
		FillRect(bounds);
		SetHighColor(colors.line);
		StrokeRect(bounds);
	}

	fTargets.clear();
	fPrinterList.frame = fFoundList.frame = fDriverList.frame = BRect();
	_DrawHeader(colors);
	float top = kHeaderHeight;
	SetHighColor(colors.line);
	StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
	top += 1;

	switch (fContent.mode) {
		case kPrinterPanelList:
			top = _DrawPrinters(top, colors);
			SetHighColor(colors.line);
			StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
			top = _DrawFound(top + 1, colors);
			break;
		case kPrinterPanelDrivers:
			top = _DrawDrivers(top, colors);
			break;
		case kPrinterPanelBusy:
			top = _DrawBusy(top, colors);
			break;
	}

	if (fContent.status.Length() > 0) {
		SetHighColor(colors.quiet);
		_DrawText(fContent.status, BPoint(18, top + 15), bounds.right - 18);
		top += kStatusHeight;
	}
	SetHighColor(colors.line);
	StrokeLine(BPoint(0, top), BPoint(bounds.right, top));
	SetHighColor(colors.accent);
	DrawString("Printer settings" B_UTF8_ELLIPSIS, BPoint(18, top + 27));
	_AddTarget(BRect(0, top + 1, bounds.right, bounds.bottom), kPrinterMsgSettings, 0, "");
}


void
PrinterView::MessageReceived(BMessage* message)
{
	if (message->what != B_MOUSE_WHEEL_CHANGED) {
		BView::MessageReceived(message);
		return;
	}
	float delta = 0;
	if (message->FindFloat("be:wheel_delta_y", &delta) != B_OK || delta == 0)
		return;
	BPoint where;
	uint32 buttons;
	GetMouse(&where, &buttons, false);
	int32 step = delta > 0 ? 1 : -1;
	if (fPrinterList.frame.Contains(where)) {
		fPrinterList.first += step;
		_Limit(fPrinterList, fContent.printers.size(), kMaxPrinters);
	} else if (fFoundList.frame.Contains(where)) {
		fFoundList.first += step;
		_Limit(fFoundList, fContent.found.size(), kMaxFound);
	} else if (fDriverList.frame.Contains(where)) {
		fDriverList.first += step;
		_Limit(fDriverList, fContent.drivers.size(), kMaxDrivers);
	}
	Invalidate();
}


void
PrinterView::MouseMoved(BPoint where, uint32 transit, const BMessage*)
{
	const Target* target = transit == B_EXITED_VIEW ? NULL : _TargetAt(where);
	uint32 what = target != NULL ? target->what : 0;
	int32 index = target != NULL ? target->index : -1;
	if (what == fHoverWhat && index == fHoverIndex)
		return;
	fHoverWhat = what;
	fHoverIndex = index;
	Invalidate();
}


void
PrinterView::MouseDown(BPoint where)
{
	const Target* target = _TargetAt(where);
	if (target == NULL)
		return;
	BMessage message(target->what);
	message.AddInt32("index", target->index);
	message.AddString("name", target->name);
	Window()->PostMessage(&message);
}


void
PrinterView::_DrawHeader(const Colors& colors)
{
	float top = 14;
	float right = Bounds().right - 14;
	SetHighColor(colors.raised);
	FillRoundRect(BRect(14, top, 14 + 40, top + 40), 10, 10);
	DrawPrinterGlyph(this, BPoint(25, top + 12), PrinterStatus(), colors.accent, colors.accent,
		colors.accent);
	BFont big(be_bold_font);
	big.SetSize(be_bold_font->Size() * 1.2f);
	SetFont(&big);
	SetHighColor(colors.text);
	DrawString("Printers", BPoint(66, top + 17));
	SetFont(be_plain_font);
	SetHighColor(colors.quiet);
	BString detail;
	if (fContent.defaultName.Length() > 0)
		detail << "Printing to " << fContent.defaultName;
	else if (fContent.printers.empty())
		detail = "No printer set up yet";
	else
		detail = "No default printer";
	_DrawText(detail, BPoint(66, top + 35), right);
}


// The small title of a list, with the part of it that shows when it is longer than that.
float
PrinterView::_DrawTitle(const char* title, size_t count, int32 shown, const List& list,
	bool spinning, float top, const Colors& colors)
{
	float right = Bounds().right - 18;
	BFont small(be_plain_font);
	small.SetSize(be_plain_font->Size() * 0.85f);
	SetFont(&small);
	SetHighColor(colors.quiet);
	if (spinning) {
		_DrawSpinner(BPoint(Bounds().right - 24, top + 14), colors);
		right -= 22;
		SetHighColor(colors.quiet);
	}
	if (static_cast<int32>(count) > shown) {
		BString part;
		part << list.first + 1 << "\xe2\x80\x93" << list.first + shown << " of "
			<< static_cast<int32>(count);
		float width = StringWidth(part.String());
		DrawString(part.String(), BPoint(right - width, top + 19));
		right -= width + 8;
	}
	_DrawText(title, BPoint(18, top + 19), right);
	SetFont(be_plain_font);
	return top + kTitleHeight;
}


float
PrinterView::_DrawEmpty(const char* text, float top, const Colors& colors)
{
	SetHighColor(colors.quiet);
	DrawString(text, BPoint(18, top + 26));
	return top + kRowHeight;
}


void
PrinterView::_DrawRow(const BRect& row, const PrinterEntry& printer, const BString& state,
	bool isDefault, bool hover, bool canRemove, const Colors& colors)
{
	if (hover || isDefault) {
		SetHighColor(colors.raised);
		FillRoundRect(row.InsetByCopy(6, 2), 8, 8);
	}
	SetHighColor(Blend(colors.panel, colors.text, 0.03f));
	FillRoundRect(BRect(row.left + 14, row.top + 5, row.left + 48, row.top + 39), 9, 9);
	rgb_color color = isDefault ? colors.accent : colors.quiet;
	DrawPrinterGlyph(this, BPoint(row.left + 22, row.top + 14), PrinterStatus(), color, color,
		color);

	bool showRemove = canRemove && hover;
	float right = showRemove ? row.right - kRemoveWidth : row.right - 18;
	BFont bold(be_bold_font);
	SetFont(&bold);
	SetHighColor(colors.text);
	_DrawText(printer.name, BPoint(row.left + 60, row.top + 19), right);
	SetFont(be_plain_font);
	SetHighColor(colors.quiet);
	_DrawText(state, BPoint(row.left + 60, row.top + 35), right);
	if (showRemove)
		DrawString("Remove", BPoint(row.right - 18 - StringWidth("Remove"), row.top + 27));
}


float
PrinterView::_DrawPrinters(float top, const Colors& colors)
{
	const std::vector<PrinterEntry>& printers = fContent.printers;
	int32 shown = _Shown(printers.size(), kMaxPrinters);
	top = _DrawTitle("MY PRINTERS", printers.size(), shown, fPrinterList, false, top, colors);
	if (shown == 0)
		return _DrawEmpty("Choose a printer below to set it up", top, colors);

	float right = Bounds().right;
	fPrinterList.frame = BRect(0, top, right, top + shown * kRowHeight - 1);
	for (int32 i = fPrinterList.first; i < fPrinterList.first + shown; i++) {
		BRect row(0, top, right, top + kRowHeight - 1);
		bool isDefault = printers[i].name == fContent.defaultName;
		bool hover = _IsHovered(kPrinterMsgChoose, i) || _IsHovered(kPrinterMsgRemove, i);
		_DrawRow(row, printers[i], PrinterStateText(printers[i], isDefault), isDefault, hover,
			true, colors);
		_AddTarget(BRect(right - kRemoveWidth, row.top, right, row.bottom), kPrinterMsgRemove, i,
			printers[i].name);
		_AddTarget(row, kPrinterMsgChoose, i, printers[i].name);
		top += kRowHeight;
	}
	return top;
}


float
PrinterView::_DrawFound(float top, const Colors& colors)
{
	const std::vector<PrinterEntry>& found = fContent.found;
	int32 shown = _Shown(found.size(), kMaxFound);
	top = _DrawTitle("AVAILABLE", found.size(), shown, fFoundList, fContent.searching, top,
		colors);
	if (shown == 0) {
		return _DrawEmpty(
			fContent.searching ? "Searching" B_UTF8_ELLIPSIS : "No other printers found", top,
			colors);
	}

	float right = Bounds().right;
	fFoundList.frame = BRect(0, top, right, top + shown * kRowHeight - 1);
	for (int32 i = fFoundList.first; i < fFoundList.first + shown; i++) {
		BRect row(0, top, right, top + kRowHeight - 1);
		_DrawRow(row, found[i], PrinterFoundText(found[i]), false,
			_IsHovered(kPrinterMsgFound, i), false, colors);
		_AddTarget(row, kPrinterMsgFound, i, found[i].name);
		top += kRowHeight;
	}
	return top;
}


float
PrinterView::_DrawDrivers(float top, const Colors& colors)
{
	const std::vector<BString>& drivers = fContent.drivers;
	int32 shown = _Shown(drivers.size(), kMaxDrivers);
	BString title("DRIVER FOR ");
	title << fContent.subject;
	top = _DrawTitle(title.String(), drivers.size(), shown, fDriverList, false, top, colors);

	float right = Bounds().right;
	fDriverList.frame = BRect(0, top, right, top + shown * kDriverRowHeight - 1);
	for (int32 i = fDriverList.first; i < fDriverList.first + shown; i++) {
		BRect row(0, top, right, top + kDriverRowHeight - 1);
		if (_IsHovered(kPrinterMsgDriver, i)) {
			SetHighColor(colors.raised);
			FillRoundRect(row.InsetByCopy(6, 2), 8, 8);
		}
		SetHighColor(colors.text);
		_DrawText(drivers[i], BPoint(18, row.top + 20), right - 18);
		_AddTarget(row, kPrinterMsgDriver, i, drivers[i]);
		top += kDriverRowHeight;
	}
	if (shown == 0) {
		SetHighColor(colors.quiet);
		DrawString("No printer drivers are installed", BPoint(18, top + 20));
		top += kDriverRowHeight;
	}

	BRect button(right - 14 - 90, top + 9, right - 24, top + 33);
	_DrawButton(button, "Back", colors);
	_AddTarget(button, kPrinterMsgBack, 0, "");
	return top + kRowHeight;
}


// The same card the Bluetooth panel shows while it pairs a device.
float
PrinterView::_DrawBusy(float top, const Colors& colors)
{
	float right = Bounds().right;
	List none;
	none.first = 0;
	top = _DrawTitle(fContent.subject.String(), 0, 0, none, true, top, colors);
	SetHighColor(colors.raised);
	FillRoundRect(BRect(14, top, right - 14, top + 88), 10, 10);
	BFont big(be_plain_font);
	big.SetSize(be_plain_font->Size() * 1.1f);
	SetFont(&big);
	SetHighColor(colors.text);
	DrawString("One moment" B_UTF8_ELLIPSIS, BPoint(28, top + 26));
	SetFont(be_plain_font);
	SetHighColor(colors.quiet);
	DrawString("A driver can open a window with questions.", BPoint(28, top + 46));
	BRect button(right - 14 - 90, top + 54, right - 24, top + 78);
	_DrawButton(button, "Close", colors);
	_AddTarget(button, kPrinterMsgBack, 0, "");
	return top + kCardHeight;
}


void
PrinterView::_DrawButton(const BRect& frame, const char* label, const Colors& colors)
{
	rgb_color color = Blend(colors.raised, colors.text, 0.12f);
	if (fBackdrop != NULL)
		color = make_color(colors.text.red, colors.text.green, colors.text.blue, 56);
	SetHighColor(color);
	FillRoundRect(frame, 6, 6);
	SetHighColor(colors.text);
	DrawString(label,
		BPoint(floorf((frame.left + frame.right - StringWidth(label)) / 2), frame.top + 17));
}


void
PrinterView::_DrawSpinner(BPoint center, const Colors& colors)
{
	SetPenSize(2);
	SetHighColor(colors.faint);
	StrokeEllipse(center, 6, 6);
	SetHighColor(colors.accent);
	StrokeArc(center, 6, 6, fSpin, 90);
	SetPenSize(1);
}


// Printers have long names, so every text is cut at the edge it must not cross.
void
PrinterView::_DrawText(const BString& text, BPoint where, float right)
{
	BString line(text);
	TruncateString(&line, B_TRUNCATE_END, right - where.x);
	DrawString(line.String(), where);
}


void
PrinterView::_AddTarget(const BRect& frame, uint32 what, int32 index, const BString& name)
{
	Target target;
	target.frame = frame;
	target.what = what;
	target.index = index;
	target.name = name;
	fTargets.push_back(target);
}


bool
PrinterView::_IsHovered(uint32 what, int32 index) const
{
	return fHoverWhat == what && fHoverIndex == index;
}


const PrinterView::Target*
PrinterView::_TargetAt(BPoint where) const
{
	for (size_t i = 0; i < fTargets.size(); i++) {
		if (fTargets[i].frame.Contains(where))
			return &fTargets[i];
	}
	return NULL;
}


int32
PrinterView::_Shown(size_t count, int32 most)
{
	return std::min(static_cast<int32>(count), most);
}


void
PrinterView::_Limit(List& list, size_t count, int32 most)
{
	int32 last = static_cast<int32>(count) - _Shown(count, most);
	list.first = std::max<int32>(0, std::min(list.first, last));
}
