/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Calculator: a compact scientific calculator after idea 1 of the calculator concepts
// (design/screens/calculator-options.html). A display like an LCD shows the expression, the
// answer and the state (2nd, degrees or radians, hyp, memory). Below are the keys, in a tactile
// raised style. The display takes the keyboard too: whole expressions such as "sqrt(x) * 2^10"
// or "12% of 80" can be typed. The answer shows while typing, Enter keeps it as "ans". The math
// is in Expression.cpp.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Application.h>
#include <AutoLocker.h>
#include <Clipboard.h>
#include <GradientLinear.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <Message.h>
#include <String.h>
#include <StringView.h>
#include <View.h>
#include <Window.h>

#include "Expression.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"

using namespace Nocturne;


static const char* kSignature = "application/x-vnd.Nocturne-Calculator";

static const uint32 kMsgKey = 'ckey';
static const uint32 kMsgText = 'ctxt';
static const uint32 kMsgBackspace = 'cbsp';
static const uint32 kMsgEnter = 'cent';
static const uint32 kMsgClear = 'cclr';
static const uint32 kMsgCopy = 'ccpy';
static const uint32 kMsgPaste = 'cpst';

enum KeyKind {
	kKeyDigit,
	kKeyOperator,
	kKeyFunction,
	kKeyAccent,
	kKeyEquals
};

enum KeyAction {
	kActionInsert,
	kActionSecond,
	kActionHyperbolic,
	kActionMode,
	kActionClear,
	kActionBackspace,
	kActionEquals,
	kActionNegate,
	kActionMemoryClear,
	kActionMemoryRecall,
	kActionMemoryAdd,
	kActionMemorySubtract
};

// What a key shows and types. "alternate" and "alternateText" are used while 2nd is on, and a
// key that is "hyperbolic" types sinh for sin (and so on) while hyp is on.
struct KeyDefinition {
	const char*	label;
	const char*	text;
	const char*	alternate;
	const char*	alternateText;
	KeyKind		kind;
	KeyAction	action;
	bool		hyperbolic;
	int32		column;
	int32		row;
	int32		columns;
	int32		rows;
};

static const KeyDefinition kKeys[] = {
	{"2nd", NULL, NULL, NULL, kKeyFunction, kActionSecond, false, 0, 0, 1, 1},
	{"Mode", NULL, NULL, NULL, kKeyFunction, kActionMode, false, 1, 0, 1, 1},
	{"hyp", NULL, NULL, NULL, kKeyFunction, kActionHyperbolic, false, 2, 0, 1, 1},
	{"sin", "sin(", "asin", "asin(", kKeyFunction, kActionInsert, true, 3, 0, 1, 1},
	{"cos", "cos(", "acos", "acos(", kKeyFunction, kActionInsert, true, 4, 0, 1, 1},
	{"tan", "tan(", "atan", "atan(", kKeyFunction, kActionInsert, true, 5, 0, 1, 1},

	{"log", "log(", "10^x", "10^", kKeyFunction, kActionInsert, false, 0, 1, 1, 1},
	{"ln", "ln(", "e^x", "exp(", kKeyFunction, kActionInsert, false, 1, 1, 1, 1},
	{"x\xC2\xB2", "^2", "x\xC2\xB3", "^3", kKeyFunction, kActionInsert, false, 2, 1, 1, 1},
	{"\xE2\x88\x9A", "sqrt(", "3\xE2\x88\x9A", "cbrt(", kKeyFunction, kActionInsert, false, 3, 1, 1,
		1},
	{"x^y", "^", NULL, NULL, kKeyFunction, kActionInsert, false, 4, 1, 1, 1},
	{"\xCF\x80", "\xCF\x80", NULL, NULL, kKeyFunction, kActionInsert, false, 5, 1, 1, 1},

	{"e", "e", NULL, NULL, kKeyFunction, kActionInsert, false, 0, 2, 1, 1},
	{"(", "(", "|x|", "abs(", kKeyFunction, kActionInsert, false, 1, 2, 1, 1},
	{")", ")", NULL, NULL, kKeyFunction, kActionInsert, false, 2, 2, 1, 1},
	{"%", "%", NULL, NULL, kKeyFunction, kActionInsert, false, 3, 2, 1, 1},
	{"n!", "!", NULL, NULL, kKeyFunction, kActionInsert, false, 4, 2, 1, 1},
	{"Ans", "ans", NULL, NULL, kKeyFunction, kActionInsert, false, 5, 2, 1, 1},

	{"7", "7", NULL, NULL, kKeyDigit, kActionInsert, false, 0, 3, 1, 1},
	{"8", "8", NULL, NULL, kKeyDigit, kActionInsert, false, 1, 3, 1, 1},
	{"9", "9", NULL, NULL, kKeyDigit, kActionInsert, false, 2, 3, 1, 1},
	{"\xC3\xB7", "\xC3\xB7", NULL, NULL, kKeyOperator, kActionInsert, false, 3, 3, 1, 1},
	{"C/AC", NULL, NULL, NULL, kKeyAccent, kActionClear, false, 4, 3, 1, 1},
	{"MC", NULL, NULL, NULL, kKeyOperator, kActionMemoryClear, false, 5, 3, 1, 1},

	{"4", "4", NULL, NULL, kKeyDigit, kActionInsert, false, 0, 4, 1, 1},
	{"5", "5", NULL, NULL, kKeyDigit, kActionInsert, false, 1, 4, 1, 1},
	{"6", "6", NULL, NULL, kKeyDigit, kActionInsert, false, 2, 4, 1, 1},
	{"\xC3\x97", "\xC3\x97", NULL, NULL, kKeyOperator, kActionInsert, false, 3, 4, 1, 1},
	{"DEL", NULL, NULL, NULL, kKeyAccent, kActionBackspace, false, 4, 4, 1, 1},
	{"MR", NULL, NULL, NULL, kKeyOperator, kActionMemoryRecall, false, 5, 4, 1, 1},

	{"1", "1", NULL, NULL, kKeyDigit, kActionInsert, false, 0, 5, 1, 1},
	{"2", "2", NULL, NULL, kKeyDigit, kActionInsert, false, 1, 5, 1, 1},
	{"3", "3", NULL, NULL, kKeyDigit, kActionInsert, false, 2, 5, 1, 1},
	{"\xE2\x88\x92", "\xE2\x88\x92", NULL, NULL, kKeyOperator, kActionInsert, false, 3, 5, 1, 1},
	{"ENTER", NULL, NULL, NULL, kKeyEquals, kActionEquals, false, 4, 5, 1, 2},
	{"M+", NULL, NULL, NULL, kKeyOperator, kActionMemoryAdd, false, 5, 5, 1, 1},

	{"0", "0", NULL, NULL, kKeyDigit, kActionInsert, false, 0, 6, 1, 1},
	{".", ".", NULL, NULL, kKeyDigit, kActionInsert, false, 1, 6, 1, 1},
	{"+/-", NULL, NULL, NULL, kKeyDigit, kActionNegate, false, 2, 6, 1, 1},
	{"+", "+", NULL, NULL, kKeyOperator, kActionInsert, false, 3, 6, 1, 1},
	{"M-", NULL, NULL, NULL, kKeyOperator, kActionMemorySubtract, false, 5, 6, 1, 1}
};

static const int32 kKeyCount = sizeof(kKeys) / sizeof(kKeys[0]);

static const char* const kMinus = "\xE2\x88\x92";


static rgb_color
MixColor(rgb_color first, rgb_color second, int32 percent)
{
	rgb_color color;
	color.red = static_cast<uint8>(first.red + (second.red - first.red) * percent / 100);
	color.green = static_cast<uint8>(first.green + (second.green - first.green) * percent / 100);
	color.blue = static_cast<uint8>(first.blue + (second.blue - first.blue) * percent / 100);
	color.alpha = 255;
	return color;
}


// The glass of the display: cream, from the design's text color and amber, the same cream as
// the gauges of the player.
static rgb_color
GlassColor()
{
	return make_color(0xee, 0xe0, 0xb3);
}


static rgb_color
InkColor()
{
	return make_color(0x2a, 0x20, 0x10);
}


// ------------------------------------------------------------------------------- display

// The display: the expression small on top, the answer large under it, and the state badges.
// It has the keyboard focus, so typing goes into the expression.
class DisplayView : public BView {
public:
	DisplayView()
		:
		BView("display", B_WILL_DRAW | B_NAVIGABLE | B_FULL_UPDATE_ON_RESIZE),
		fSecond(false),
		fDegrees(true),
		fHyperbolic(false),
		fMemory(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
	}

	virtual BSize
	MinSize()
	{
		return BSize(330, 104);
	}

	virtual BSize
	MaxSize()
	{
		return BSize(B_SIZE_UNLIMITED, 104);
	}

	void
	SetExpression(const char* expression)
	{
		fExpression = expression;
		Invalidate();
	}

	void
	SetResult(const char* result)
	{
		fResult = result;
		Invalidate();
	}

	// A mistake in the expression, shown small at the right of the badges.
	void
	SetProblem(const char* problem)
	{
		fProblem = problem;
		Invalidate();
	}

	void
	SetBadges(bool second, bool degrees, bool hyperbolic, bool memory)
	{
		fSecond = second;
		fDegrees = degrees;
		fHyperbolic = hyperbolic;
		fMemory = memory;
		Invalidate();
	}

	virtual void
	Draw(BRect)
	{
		BRect bounds = Bounds();
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(bounds);

		rgb_color glass = GlassColor();
		rgb_color ink = InkColor();
		BRect face = bounds.InsetBySelf(0.5f, 0.5f);
		BGradientLinear gradient(face.LeftTop(), face.LeftBottom());
		gradient.AddColor(MixColor(glass, make_color(0xff, 0xff, 0xf0), 45), 0);
		gradient.AddColor(MixColor(glass, make_color(0x93, 0x60, 0x0f), 20), 255);
		SetDrawingMode(B_OP_ALPHA);
		FillRoundRect(face, 6, 6, gradient);
		SetHighColor(ink.red, ink.green, ink.blue, 200);
		StrokeRoundRect(face, 6, 6);
		SetHighColor(ink.red, ink.green, ink.blue, 40);
		StrokeLine(BPoint(face.left + 5, face.top + 2), BPoint(face.right - 5, face.top + 2));

		float room = face.Width() - 28;

		// the expression, from its end when it is too long for the display
		BFont small(be_fixed_font);
		small.SetSize(13);
		SetFont(&small);
		BString expression(fExpression);
		small.TruncateString(&expression, B_TRUNCATE_BEGINNING, room);
		SetHighColor(ink.red, ink.green, ink.blue, 190);
		DrawString(expression, BPoint(face.right - 14 - small.StringWidth(expression), 25));
		SetHighColor(ink.red, ink.green, ink.blue, 150);
		FillRect(BRect(face.right - 12, 14, face.right - 11, 27));

		// the answer, smaller when it is long
		float size = 34;
		BFont large(be_plain_font);
		for (;;) {
			large.SetSize(size);
			if (size <= 14 || large.StringWidth(fResult.String()) <= room)
				break;
			size -= 2;
		}
		SetFont(&large);
		SetHighColor(ink);
		DrawString(fResult.String(),
			BPoint(face.right - 14 - large.StringWidth(fResult.String()), 64));

		// the badges
		BFont badge(be_bold_font);
		badge.SetSize(9);
		SetFont(&badge);
		float left = face.left + 10;
		float top = face.bottom - 22;
		left += _Badge(left, top, "2ND", fSecond);
		left += _Badge(left, top, fDegrees ? "DEG" : "RAD", true);
		left += _Badge(left, top, "HYP", fHyperbolic);
		left += _Badge(left, top, "M", fMemory);

		if (fProblem.Length() > 0) {
			BFont note(be_plain_font);
			note.SetSize(11);
			SetFont(&note);
			BString problem(fProblem);
			note.TruncateString(&problem, B_TRUNCATE_END, face.right - 14 - left);
			SetHighColor(make_color(0x8a, 0x2a, 0x1c));
			DrawString(problem, BPoint(face.right - 14 - note.StringWidth(problem),
				face.bottom - 11));
		}
		SetFont(be_plain_font);
		SetDrawingMode(B_OP_COPY);
	}

	virtual void
	MouseDown(BPoint)
	{
		MakeFocus(true);
	}

	virtual void
	KeyDown(const char* bytes, int32 count)
	{
		BMessage message;
		if ((modifiers() & B_COMMAND_KEY) != 0) {
			if (bytes[0] == 'c' || bytes[0] == 'C')
				Window()->PostMessage(kMsgCopy);
			else if (bytes[0] == 'v' || bytes[0] == 'V')
				Window()->PostMessage(kMsgPaste);
			return;
		}
		switch (bytes[0]) {
			case B_BACKSPACE:
				Window()->PostMessage(kMsgBackspace);
				return;
			case B_ENTER:
			case '=':
				Window()->PostMessage(kMsgEnter);
				return;
			case B_ESCAPE:
				Window()->PostMessage(kMsgClear);
				return;
		}
		// the printable keys go into the expression as they are
		if (static_cast<uint8>(bytes[0]) >= 0x20 && bytes[0] != B_DELETE) {
			message.what = kMsgText;
			message.AddString("text", BString(bytes, count));
			Window()->PostMessage(&message);
		}
	}

private:
	// One small label; lit, it is dark with cream letters, otherwise an outline. Gives its width.
	float
	_Badge(float left, float top, const char* label, bool lit)
	{
		rgb_color ink = InkColor();
		float width = StringWidth(label) + 10;
		BRect box(left, top, left + width, top + 13);
		if (lit) {
			SetHighColor(ink);
			FillRoundRect(box, 3, 3);
			SetHighColor(GlassColor());
		} else {
			SetHighColor(ink.red, ink.green, ink.blue, 70);
			StrokeRoundRect(box, 3, 3);
			SetHighColor(ink.red, ink.green, ink.blue, 110);
		}
		DrawString(label, BPoint(left + 5, top + 10));
		return width + 5;
	}

	BString fExpression;
	BString fResult;
	BString fProblem;
	bool fSecond;
	bool fDegrees;
	bool fHyperbolic;
	bool fMemory;
};


// ---------------------------------------------------------------------------------- keys

// One key of the keypad: a raised key with a lit top edge. The digits are light, the functions
// dark, the operators and the memory keys bronze, and clear, delete and enter amber.
class KeyView : public BView {
public:
	KeyView(const KeyDefinition& definition, int32 index)
		:
		BView(definition.label, B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
		fDefinition(definition),
		fLabel(definition.label),
		fIndex(index),
		fActive(false),
		fHover(false),
		fPressed(false)
	{
		SetViewColor(B_TRANSPARENT_COLOR);
		SetExplicitMinSize(BSize(48, 36));
		SetExplicitPreferredSize(BSize(54, 38));
		SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	}

	void
	SetLabel(const char* label)
	{
		fLabel = label;
		Invalidate();
	}

	void
	SetActive(bool active)
	{
		if (fActive != active) {
			fActive = active;
			Invalidate();
		}
	}

	virtual void
	Draw(BRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);

		rgb_color fill;
		rgb_color label;
		switch (fDefinition.kind) {
			case kKeyDigit:
				fill = MixColor(panel, text, 17);
				label = text;
				break;
			case kKeyOperator:
				fill = MixColor(panel, accent, 38);
				label = MixColor(text, accent, 20);
				break;
			case kKeyAccent:
			case kKeyEquals:
				fill = accent;
				label = InkColor();
				break;
			default:
				fill = MixColor(panel, text, 8);
				label = MixColor(panel, text, 78);
				break;
		}
		if (fActive) {
			fill = accent;
			label = InkColor();
		}
		if (fPressed)
			fill = MixColor(fill, make_color(0, 0, 0), 28);
		else if (fHover)
			fill = MixColor(fill, make_color(255, 255, 255), 10);

		BRect bounds = Bounds();
		SetHighColor(panel);
		FillRect(bounds);

		// the key stands a little over the pad: a dark rim, a lit top edge and a shadow below
		BRect key = bounds.InsetBySelf(0.5f, 0.5f);
		key.bottom -= 1;
		SetDrawingMode(B_OP_ALPHA);
		SetHighColor(0, 0, 0, 110);
		FillRoundRect(key.OffsetByCopy(0, 1.5f), 6, 6);
		BGradientLinear gradient(key.LeftTop(), key.LeftBottom());
		gradient.AddColor(fPressed ? MixColor(fill, make_color(0, 0, 0), 10)
			: MixColor(fill, make_color(255, 255, 255), 16), 0);
		gradient.AddColor(fPressed ? fill : MixColor(fill, make_color(0, 0, 0), 14), 255);
		FillRoundRect(key, 6, 6, gradient);
		SetHighColor(0, 0, 0, 150);
		StrokeRoundRect(key, 6, 6);
		if (!fPressed) {
			SetHighColor(255, 255, 255, 46);
			StrokeLine(BPoint(key.left + 5, key.top + 1.5f), BPoint(key.right - 5, key.top + 1.5f));
		}

		BFont font(be_plain_font);
		float size = 12;
		if (fDefinition.kind == kKeyDigit && fDefinition.action == kActionInsert)
			size = 17;
		else if (fDefinition.kind == kKeyOperator && fDefinition.action == kActionInsert)
			size = 17;
		else if (fDefinition.kind == kKeyEquals)
			size = 12;
		font.SetSize(size);
		if (fDefinition.kind == kKeyAccent || fDefinition.kind == kKeyEquals)
			font.SetFace(B_BOLD_FACE);
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		float width = font.StringWidth(fLabel.String());
		SetHighColor(label);
		float offset = fPressed ? 1 : 0;
		DrawString(fLabel.String(),
			BPoint(bounds.left + (bounds.Width() - width) / 2,
				offset + bounds.top + (bounds.Height() - 1 + height.ascent - height.descent) / 2));
		SetFont(be_plain_font);
		SetDrawingMode(B_OP_COPY);
	}

	virtual void
	MouseDown(BPoint)
	{
		fPressed = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		Invalidate();
	}

	virtual void
	MouseUp(BPoint where)
	{
		bool inside = Bounds().Contains(where);
		bool wasPressed = fPressed;
		fPressed = false;
		Invalidate();
		if (wasPressed && inside) {
			BMessage message(kMsgKey);
			message.AddInt32("index", fIndex);
			Window()->PostMessage(&message);
		}
	}

	virtual void
	MouseMoved(BPoint where, uint32 transit, const BMessage*)
	{
		bool hover = transit != B_EXITED_VIEW && Bounds().Contains(where);
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
	}

private:
	const KeyDefinition&	fDefinition;
	BString					fLabel;
	int32					fIndex;
	bool					fActive;
	bool					fHover;
	bool					fPressed;
};


// ------------------------------------------------------------------------------- window

class CalculatorWindow : public BWindow {
public:
	NOCTURNE_GUARDED_DISPATCH(BWindow, "CalculatorWindow")
								CalculatorWindow();
	virtual						~CalculatorWindow();

	virtual	bool				QuitRequested();
	virtual	void				MessageReceived(BMessage* message);

private:
			void				_Press(int32 index);
			void				_Insert(const char* text);
			void				_Backspace();
			void				_Clear();
			void				_Wrap(const char* before, const char* after);
			void				_Negate();
			void				_Keep();
			void				_Update();
			void				_UpdateKeys();
			void				_Memory(KeyAction action);
			bool				_CurrentValue(double* value);
			void				_Copy();
			void				_Paste();
			void				_SetLine(const char* text);

			Calculation			fCalculation;
			Settings			fSettings;
			DisplayView*		fDisplay;
			BStringView*		fStatus;
			KeyView*			fKeyViews[kKeyCount];
			BString				fExpression;
			BString				fResult;
			double				fMemory;
			bool				fSecond;
			bool				fHyperbolic;
			bool				fFresh;
			bool				fShowProblems;
};


CalculatorWindow::CalculatorWindow()
	:
	BWindow(BRect(120, 90, 500, 560), "Calculator", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("calculator"),
	fMemory(0),
	fSecond(false),
	fHyperbolic(false),
	fFresh(false),
	fShowProblems(false)
{
	fSettings.Load();
	fCalculation.SetDegrees(fSettings.Get("angle", "degrees") != "radians");

	fDisplay = new DisplayView();
	fStatus = new BStringView("status", "");
	BFont statusFont(be_plain_font);
	statusFont.SetSize(11);
	fStatus->SetFont(&statusFont);
	fStatus->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);

	BGridLayout* grid = new BGridLayout(6, 6);
	BView* keypad = new BView("keypad", B_WILL_DRAW);
	keypad->SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));
	keypad->SetLayout(grid);
	for (int32 i = 0; i < kKeyCount; i++) {
		fKeyViews[i] = new KeyView(kKeys[i], i);
		grid->AddView(fKeyViews[i], kKeys[i].column, kKeys[i].row, kKeys[i].columns,
			kKeys[i].rows);
	}

	BLayoutBuilder::Group<>(this, B_VERTICAL, 8)
		.SetInsets(12)
		.Add(fDisplay)
		.Add(keypad)
		.Add(fStatus);

	_UpdateKeys();
	_Update();

	float left = fSettings.GetInt("left", -1);
	float top = fSettings.GetInt("top", -1);
	if (left >= 0 && top >= 0)
		MoveTo(left, top);
	fDisplay->MakeFocus(true);
}


CalculatorWindow::~CalculatorWindow()
{
}


bool
CalculatorWindow::QuitRequested()
{
	fSettings.SetInt("left", static_cast<int32>(Frame().left));
	fSettings.SetInt("top", static_cast<int32>(Frame().top));
	fSettings.Set("angle", fCalculation.Degrees() ? "degrees" : "radians");
	fSettings.Save();
	be_app->PostMessage(B_QUIT_REQUESTED);
	return true;
}


void
CalculatorWindow::MessageReceived(BMessage* message)
{
	switch (message->what) {
		case kMsgKey:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK)
				_Press(index);
			break;
		}

		case kMsgText:
		{
			const char* text;
			if (message->FindString("text", &text) == B_OK)
				_Insert(text);
			break;
		}

		case kMsgBackspace:
			_Backspace();
			break;

		case kMsgEnter:
			_Keep();
			break;

		case kMsgClear:
			_SetLine("");
			fFresh = false;
			fShowProblems = false;
			_Update();
			break;

		case kMsgCopy:
			_Copy();
			break;

		case kMsgPaste:
			_Paste();
			break;

		default:
			BWindow::MessageReceived(message);
			break;
	}
}


void
CalculatorWindow::_Press(int32 index)
{
	if (index < 0 || index >= kKeyCount)
		return;
	const KeyDefinition& key = kKeys[index];
	switch (key.action) {
		case kActionInsert:
		{
			const char* text = key.text;
			if (fSecond && key.alternateText != NULL)
				text = key.alternateText;
			BString hyperbolic;
			if (fHyperbolic && key.hyperbolic) {
				// sin( becomes sinh(, and asin( becomes asinh(
				hyperbolic = text;
				hyperbolic.ReplaceLast("(", "h(");
				text = hyperbolic.String();
			}
			_Insert(text);
			break;
		}
		case kActionSecond:
			fSecond = !fSecond;
			_UpdateKeys();
			break;
		case kActionHyperbolic:
			fHyperbolic = !fHyperbolic;
			_UpdateKeys();
			break;
		case kActionMode:
			fCalculation.SetDegrees(!fCalculation.Degrees());
			_UpdateKeys();
			_Update();
			break;
		case kActionClear:
			_Clear();
			break;
		case kActionBackspace:
			_Backspace();
			break;
		case kActionEquals:
			_Keep();
			break;
		case kActionNegate:
			_Negate();
			break;
		case kActionMemoryClear:
		case kActionMemoryRecall:
		case kActionMemoryAdd:
		case kActionMemorySubtract:
			_Memory(key.action);
			break;
	}
	fDisplay->MakeFocus(true);
}


// Types at the end of the expression. A fresh answer that is on the line is replaced by what is
// typed, unless it is an operator or the like, which goes on from the answer.
void
CalculatorWindow::_Insert(const char* text)
{
	static const char* const kContinues[] = {"+", "-", "*", "/", "^", "!", "%", "\xC3\x97",
		"\xC3\xB7", "\xE2\x88\x92", NULL};
	if (fFresh) {
		bool continues = false;
		for (int32 i = 0; kContinues[i] != NULL; i++) {
			if (strncmp(text, kContinues[i], strlen(kContinues[i])) == 0)
				continues = true;
		}
		if (!continues)
			fExpression = "";
		fFresh = false;
	}
	fExpression << text;
	fShowProblems = false;
	_Update();
}


void
CalculatorWindow::_Backspace()
{
	if (fExpression.Length() == 0)
		return;
	// remove a whole character, which may take several bytes
	int32 cut = fExpression.Length() - 1;
	while (cut > 0 && (static_cast<uint8>(fExpression.ByteAt(cut)) & 0xC0) == 0x80)
		cut--;
	fExpression.Truncate(cut);
	fFresh = false;
	fShowProblems = false;
	_Update();
}


// C clears the expression. With nothing to clear, it is AC: the names and the memory go too.
void
CalculatorWindow::_Clear()
{
	if (fExpression.Length() == 0) {
		fCalculation.ClearVariables();
		fMemory = 0;
		_UpdateKeys();
	}
	_SetLine("");
	fFresh = false;
	fShowProblems = false;
	_Update();
}


void
CalculatorWindow::_Wrap(const char* before, const char* after)
{
	if (fExpression.Length() == 0)
		return;
	BString wrapped(before);
	wrapped << fExpression << after;
	_SetLine(wrapped.String());
	fFresh = false;
	fShowProblems = false;
	_Update();
}


void
CalculatorWindow::_Negate()
{
	if (fExpression.Length() == 0)
		return;
	BString line = fExpression;
	if (line.StartsWith("\xE2\x88\x92(") && line.EndsWith(")")) {
		line.Remove(0, 4);
		line.Truncate(line.Length() - 1);
	} else if (line.StartsWith(kMinus) && line.FindFirst('(') < 0 && line.FindFirst('+') < 0
		&& line.FindFirst("\xE2\x88\x92", 3) < 0 && line.FindFirst('*') < 0
		&& line.FindFirst("\xC3\x97") < 0 && line.FindFirst('/') < 0
		&& line.FindFirst("\xC3\xB7") < 0) {
		line.Remove(0, 3);
	} else {
		BString wrapped(kMinus);
		wrapped << '(' << line << ')';
		line = wrapped;
	}
	_SetLine(line.String());
	fFresh = false;
	fShowProblems = false;
	_Update();
}


// Enter: keep the line. A good answer goes onto the line, ready for more, and becomes "ans".
void
CalculatorWindow::_Keep()
{
	if (fExpression.Length() == 0)
		return;
	double result;
	std::string error;
	if (!fCalculation.Evaluate(fExpression.String(), &result, &error, true)) {
		fShowProblems = true;
		fDisplay->SetProblem(error.c_str());
		return;
	}
	BString answer(Calculation::Format(result).c_str());
	_SetLine(answer.String());
	fFresh = true;
	fShowProblems = false;
	_Update();
}


// The answer as the line stands, without keeping anything
void
CalculatorWindow::_Update()
{
	fDisplay->SetExpression(fExpression.String());
	fDisplay->SetBadges(fSecond, fCalculation.Degrees(), fHyperbolic, fMemory != 0);

	BString status("Mode: ");
	status << (fCalculation.Degrees() ? "Degree" : "Radian") << "  -  Memory: "
		<< Calculation::Format(fMemory).c_str();
	fStatus->SetText(status.String());

	fDisplay->SetProblem("");
	if (fExpression.Length() == 0) {
		fDisplay->SetResult("0");
		return;
	}
	double result;
	std::string error;
	if (fCalculation.Evaluate(fExpression.String(), &result, &error, false)) {
		fDisplay->SetResult(Calculation::Format(result).c_str());
		return;
	}
	// a line that is not finished yet is not a mistake
	fDisplay->SetResult("");
	if (fShowProblems)
		fDisplay->SetProblem(error.c_str());
}


// The labels of the keys that change with 2nd, and the lit state of 2nd, hyp and Mode.
void
CalculatorWindow::_UpdateKeys()
{
	for (int32 i = 0; i < kKeyCount; i++) {
		const KeyDefinition& key = kKeys[i];
		if (key.alternate != NULL || key.hyperbolic) {
			BString label(fSecond && key.alternate != NULL ? key.alternate : key.label);
			if (fHyperbolic && key.hyperbolic)
				label << "h";
			fKeyViews[i]->SetLabel(label.String());
		}
		if (key.action == kActionSecond)
			fKeyViews[i]->SetActive(fSecond);
		else if (key.action == kActionHyperbolic)
			fKeyViews[i]->SetActive(fHyperbolic);
	}
	_Update();
}


// The value the memory keys work on: the line as it stands, or the last answer.
bool
CalculatorWindow::_CurrentValue(double* value)
{
	if (fExpression.Length() == 0) {
		*value = fCalculation.Answer();
		return true;
	}
	std::string error;
	return fCalculation.Evaluate(fExpression.String(), value, &error, false);
}


void
CalculatorWindow::_Memory(KeyAction action)
{
	double value;
	switch (action) {
		case kActionMemoryClear:
			fMemory = 0;
			break;
		case kActionMemoryRecall:
			_Insert(Calculation::Format(fMemory).c_str());
			break;
		case kActionMemoryAdd:
			if (_CurrentValue(&value))
				fMemory += value;
			break;
		case kActionMemorySubtract:
			if (_CurrentValue(&value))
				fMemory -= value;
			break;
		default:
			break;
	}
	_Update();
}


void
CalculatorWindow::_Copy()
{
	double value;
	if (!_CurrentValue(&value))
		return;
	BString text(Calculation::Format(value).c_str());
	AutoLocker<BClipboard> locker(be_clipboard);
	if (!locker.IsLocked())
		return;
	be_clipboard->Clear();
	BMessage* clip = be_clipboard->Data();
	if (clip != NULL) {
		clip->AddData("text/plain", B_MIME_TYPE, text.String(), text.Length());
		be_clipboard->Commit();
	}
}


void
CalculatorWindow::_Paste()
{
	AutoLocker<BClipboard> locker(be_clipboard);
	if (!locker.IsLocked())
		return;
	BMessage* clip = be_clipboard->Data();
	const char* text;
	ssize_t length;
	if (clip == NULL
		|| clip->FindData("text/plain", B_MIME_TYPE, reinterpret_cast<const void**>(&text),
			&length) != B_OK)
		return;
	// one line of text: line breaks and tabs are not part of an expression
	BString pasted(text, length);
	pasted.ReplaceAll("\n", " ");
	pasted.ReplaceAll("\t", " ");
	locker.Unlock();
	_Insert(pasted.String());
}


void
CalculatorWindow::_SetLine(const char* text)
{
	fExpression = text;
}


class CalculatorApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "CalculatorApp")
	CalculatorApp()
		:
		BApplication(kSignature)
	{
	}

	virtual void
	ReadyToRun()
	{
		Nocturne::Log::Info("ready");
		(new CalculatorWindow())->Show();
	}
};


int
main()
{
	Nocturne::Log::Start("NocturneCalculator");
	try {
		CalculatorApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}
