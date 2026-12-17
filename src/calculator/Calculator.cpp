/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Calculator: a scientific keypad with a line to type on, as in
// design/screens/calculator-options.html (options C and D). The line takes whole
// expressions such as "sqrt(x) * 2^10" or "12% of 80"; the keys type into the same line.
// The answer shows while typing, Enter keeps it in the history. The math is in Expression.cpp.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <vector>

#include <Application.h>
#include <GridLayout.h>
#include <GroupLayout.h>
#include <LayoutBuilder.h>
#include <ListView.h>
#include <ListItem.h>
#include <Message.h>
#include <ScrollView.h>
#include <SpaceLayoutItem.h>
#include <String.h>
#include <StringView.h>
#include <TextControl.h>
#include <TextView.h>
#include <View.h>
#include <Window.h>

#include "Expression.h"
#include "NocturneLog.h"
#include "NocturneSettings.h"

using namespace Nocturne;


static const char* kSignature = "application/x-vnd.Nocturne-Calculator";

static const uint32 kMsgKey = 'ckey';
static const uint32 kMsgEdit = 'cedt';
static const uint32 kMsgEnter = 'cent';
static const uint32 kMsgHistory = 'chis';
static const uint32 kMsgVariable = 'cvar';

enum KeyKind {
	kKeyDigit,
	kKeyOperator,
	kKeyFunction,
	kKeyEquals
};

enum KeyAction {
	kActionInsert,
	kActionSecond,
	kActionClear,
	kActionBackspace,
	kActionEquals,
	kActionNegate,
	kActionReciprocal,
	kActionAbsolute,
	kActionDegrees,
	kActionRadians
};

// What a key shows and types. "alternate" and "alternateText" are used while 2nd is on.
struct KeyDefinition {
	const char*	label;
	const char*	text;
	const char*	alternate;
	const char*	alternateText;
	KeyKind		kind;
	KeyAction	action;
	int32		column;
	int32		row;
	int32		columns;
	int32		rows;
};

static const KeyDefinition kKeys[] = {
	{"2nd", NULL, NULL, NULL, kKeyFunction, kActionSecond, 0, 0, 1, 1},
	{"\xCF\x80", "\xCF\x80", NULL, NULL, kKeyFunction, kActionInsert, 1, 0, 1, 1},
	{"e", "e", NULL, NULL, kKeyFunction, kActionInsert, 2, 0, 1, 1},
	{"C", NULL, NULL, NULL, kKeyFunction, kActionClear, 3, 0, 1, 1},
	{"\xE2\x8C\xAB", NULL, NULL, NULL, kKeyFunction, kActionBackspace, 4, 0, 1, 1},
	{"\xC3\xB7", "\xC3\xB7", NULL, NULL, kKeyOperator, kActionInsert, 5, 0, 1, 1},

	{"sin", "sin(", "asin", "asin(", kKeyFunction, kActionInsert, 0, 1, 1, 1},
	{"cos", "cos(", "acos", "acos(", kKeyFunction, kActionInsert, 1, 1, 1, 1},
	{"tan", "tan(", "atan", "atan(", kKeyFunction, kActionInsert, 2, 1, 1, 1},
	{"(", "(", NULL, NULL, kKeyFunction, kActionInsert, 3, 1, 1, 1},
	{")", ")", NULL, NULL, kKeyFunction, kActionInsert, 4, 1, 1, 1},
	{"\xC3\x97", "\xC3\x97", NULL, NULL, kKeyOperator, kActionInsert, 5, 1, 1, 1},

	{"ln", "ln(", "e^x", "exp(", kKeyFunction, kActionInsert, 0, 2, 1, 1},
	{"log", "log(", "10^x", "10^", kKeyFunction, kActionInsert, 1, 2, 1, 1},
	{"x\xC2\xB2", "^2", "x\xC2\xB3", "^3", kKeyFunction, kActionInsert, 2, 2, 1, 1},
	{"x^y", "^", NULL, NULL, kKeyFunction, kActionInsert, 3, 2, 1, 1},
	{"n!", "!", NULL, NULL, kKeyFunction, kActionInsert, 4, 2, 1, 1},
	{"\xE2\x88\x92", "\xE2\x88\x92", NULL, NULL, kKeyOperator, kActionInsert, 5, 2, 1, 1},

	{"\xE2\x88\x9A", "sqrt(", "3\xE2\x88\x9A", "cbrt(", kKeyFunction, kActionInsert, 0, 3, 1, 1},
	{"7", "7", NULL, NULL, kKeyDigit, kActionInsert, 1, 3, 1, 1},
	{"8", "8", NULL, NULL, kKeyDigit, kActionInsert, 2, 3, 1, 1},
	{"9", "9", NULL, NULL, kKeyDigit, kActionInsert, 3, 3, 1, 1},
	{"%", "%", NULL, NULL, kKeyFunction, kActionInsert, 4, 3, 1, 1},
	{"+", "+", NULL, NULL, kKeyOperator, kActionInsert, 5, 3, 1, 1},

	{"1/x", NULL, NULL, NULL, kKeyFunction, kActionReciprocal, 0, 4, 1, 1},
	{"4", "4", NULL, NULL, kKeyDigit, kActionInsert, 1, 4, 1, 1},
	{"5", "5", NULL, NULL, kKeyDigit, kActionInsert, 2, 4, 1, 1},
	{"6", "6", NULL, NULL, kKeyDigit, kActionInsert, 3, 4, 1, 1},
	{"EXP", "e", NULL, NULL, kKeyFunction, kActionInsert, 4, 4, 1, 1},
	{"=", NULL, NULL, NULL, kKeyEquals, kActionEquals, 5, 4, 1, 3},

	{"|x|", NULL, NULL, NULL, kKeyFunction, kActionAbsolute, 0, 5, 1, 1},
	{"1", "1", NULL, NULL, kKeyDigit, kActionInsert, 1, 5, 1, 1},
	{"2", "2", NULL, NULL, kKeyDigit, kActionInsert, 2, 5, 1, 1},
	{"3", "3", NULL, NULL, kKeyDigit, kActionInsert, 3, 5, 1, 1},
	{"\xC2\xB1", NULL, NULL, NULL, kKeyFunction, kActionNegate, 4, 5, 1, 1},

	{"Deg", NULL, NULL, NULL, kKeyFunction, kActionDegrees, 0, 6, 1, 1},
	{"0", "0", NULL, NULL, kKeyDigit, kActionInsert, 1, 6, 2, 1},
	{".", ".", NULL, NULL, kKeyDigit, kActionInsert, 3, 6, 1, 1},
	{"Rad", NULL, NULL, NULL, kKeyFunction, kActionRadians, 4, 6, 1, 1}
};

static const int32 kKeyCount = sizeof(kKeys) / sizeof(kKeys[0]);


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


// One key of the keypad: a flat raised square, amber for the operators and the equals key.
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
		SetExplicitMinSize(BSize(52, 38));
		SetExplicitPreferredSize(BSize(56, 40));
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
	Draw(BRect updateRect)
	{
		rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
		rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
		rgb_color accent = ui_color(B_CONTROL_HIGHLIGHT_COLOR);

		rgb_color fill;
		rgb_color label;
		switch (fDefinition.kind) {
			case kKeyDigit:
				fill = MixColor(panel, text, 9);
				label = text;
				break;
			case kKeyOperator:
				fill = MixColor(panel, text, 13);
				label = accent;
				break;
			case kKeyEquals:
				fill = accent;
				label = panel;
				break;
			default:
				fill = MixColor(panel, text, 5);
				label = MixColor(panel, text, 72);
				break;
		}
		if (fActive) {
			fill = accent;
			label = panel;
		}
		if (fPressed)
			fill = MixColor(fill, panel, 35);
		else if (fHover)
			fill = MixColor(fill, text, 8);

		BRect bounds = Bounds();
		SetHighColor(panel);
		FillRect(bounds);
		SetHighColor(fill);
		FillRect(bounds);
		SetHighColor(MixColor(panel, text, 16));
		StrokeRect(bounds);

		BFont font(be_plain_font);
		font.SetSize(fDefinition.kind == kKeyFunction ? 12 : 15);
		if (fDefinition.kind == kKeyEquals)
			font.SetSize(20);
		SetFont(&font);
		font_height height;
		font.GetHeight(&height);
		float width = font.StringWidth(fLabel.String());
		SetHighColor(label);
		DrawString(fLabel.String(),
			BPoint(bounds.left + (bounds.Width() - width) / 2,
				bounds.top + (bounds.Height() + height.ascent - height.descent) / 2));
		(void)updateRect;
	}

	virtual void
	MouseDown(BPoint where)
	{
		fPressed = true;
		SetMouseEventMask(B_POINTER_EVENTS, B_NO_POINTER_HISTORY);
		Invalidate();
		(void)where;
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
	MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
	{
		bool hover = transit != B_EXITED_VIEW && Bounds().Contains(where);
		if (hover != fHover) {
			fHover = hover;
			Invalidate();
		}
		(void)dragMessage;
	}

private:
	const KeyDefinition&	fDefinition;
	BString					fLabel;
	int32					fIndex;
	bool					fActive;
	bool					fHover;
	bool					fPressed;
};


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
			void				_Wrap(const char* before, const char* after);
			void				_Negate();
			void				_Keep();
			void				_Update();
			void				_SetSecond(bool second);
			void				_SetDegrees(bool degrees);
			void				_FillVariables();
			void				_Show(const char* result, bool problem);
			BString				_Line() const;
			void				_Remember();
			void				_SetLine(const char* text);

			Calculation			fCalculation;
			Settings			fSettings;
			BTextControl*		fLine;
			BStringView*		fResult;
			BStringView*		fStatus;
			BListView*			fHistory;
			BListView*			fVariables;
			std::vector<BString>	fHistoryResults;
			std::vector<BString>	fVariableNames;
			KeyView*			fKeyViews[kKeyCount];
			BString				fKnownText;
			bool				fSecond;
			bool				fFresh;
			bool				fShowProblems;
};


CalculatorWindow::CalculatorWindow()
	:
	BWindow(BRect(120, 90, 600, 600), "Calculator", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("calculator"),
	fSecond(false),
	fFresh(false),
	fShowProblems(false)
{
	fSettings.Load();
	fCalculation.SetDegrees(fSettings.Get("angle", "degrees") != "radians");

	fLine = new BTextControl("line", NULL, "", new BMessage(kMsgEnter));
	fLine->SetModificationMessage(new BMessage(kMsgEdit));
	fLine->TextView()->SetAlignment(B_ALIGN_RIGHT);
	BFont lineFont(be_fixed_font);
	lineFont.SetSize(15);
	fLine->TextView()->SetFontAndColor(&lineFont);

	BFont resultFont(be_plain_font);
	resultFont.SetSize(30);
	fResult = new BStringView("result", "0");
	fResult->SetFont(&resultFont);
	fResult->SetAlignment(B_ALIGN_RIGHT);
	fResult->SetExplicitMinSize(BSize(300, 40));
	fStatus = new BStringView("status", "");
	fStatus->SetAlignment(B_ALIGN_RIGHT);
	BFont statusFont(be_plain_font);
	statusFont.SetSize(11);
	fStatus->SetFont(&statusFont);

	BGridLayout* grid = new BGridLayout(6, 6);
	BView* keypad = new BView("keypad", B_WILL_DRAW);
	keypad->SetViewColor(B_TRANSPARENT_COLOR);
	keypad->SetLayout(grid);
	for (int32 i = 0; i < kKeyCount; i++) {
		fKeyViews[i] = new KeyView(kKeys[i], i);
		grid->AddView(fKeyViews[i], kKeys[i].column, kKeys[i].row, kKeys[i].columns,
			kKeys[i].rows);
	}

	fHistory = new BListView("history");
	fHistory->SetInvocationMessage(new BMessage(kMsgHistory));
	BScrollView* historyScroll = new BScrollView("historyScroll", fHistory, 0, false, true,
		B_FANCY_BORDER);
	historyScroll->SetExplicitMinSize(BSize(170, 120));
	fVariables = new BListView("variables");
	fVariables->SetInvocationMessage(new BMessage(kMsgVariable));
	BScrollView* variableScroll = new BScrollView("variableScroll", fVariables, 0, false, true,
		B_FANCY_BORDER);
	variableScroll->SetExplicitMinSize(BSize(170, 70));
	variableScroll->SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, 110));

	BStringView* historyLabel = new BStringView("historyLabel", "HISTORY");
	BStringView* variableLabel = new BStringView("variableLabel", "NAMES");
	BFont labelFont(be_plain_font);
	labelFont.SetSize(10);
	historyLabel->SetFont(&labelFont);
	variableLabel->SetFont(&labelFont);
	historyLabel->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);
	variableLabel->SetHighUIColor(B_PANEL_TEXT_COLOR, B_DARKEN_1_TINT);

	BLayoutBuilder::Group<>(this, B_HORIZONTAL, 12)
		.SetInsets(12)
		.AddGroup(B_VERTICAL, 4)
			.Add(fLine)
			.Add(fResult)
			.Add(fStatus)
			.AddStrut(2)
			.Add(keypad)
		.End()
		.AddGroup(B_VERTICAL, 4)
			.Add(historyLabel)
			.Add(historyScroll)
			.Add(variableLabel)
			.Add(variableScroll)
		.End();

	_SetDegrees(fCalculation.Degrees());
	_FillVariables();
	_Update();

	float left = fSettings.GetInt("left", -1);
	float top = fSettings.GetInt("top", -1);
	if (left >= 0 && top >= 0)
		MoveTo(left, top);
	fLine->MakeFocus(true);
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

		case kMsgEdit:
			// The text control also reports the changes made here. Only a line that differs from
			// the one remembered was typed by the user.
			if (_Line() != fKnownText) {
				fFresh = false;
				fShowProblems = false;
				_Remember();
			}
			_Update();
			break;

		case kMsgEnter:
			_Keep();
			break;

		case kMsgHistory:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK && index >= 0
				&& index < static_cast<int32>(fHistoryResults.size())) {
				_Insert(fHistoryResults[index].String());
			}
			break;
		}

		case kMsgVariable:
		{
			int32 index;
			if (message->FindInt32("index", &index) == B_OK && index >= 0
				&& index < static_cast<int32>(fVariableNames.size())) {
				_Insert(fVariableNames[index].String());
			}
			break;
		}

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
			_Insert(text);
			break;
		}
		case kActionSecond:
			_SetSecond(!fSecond);
			break;
		case kActionClear:
			_SetLine("");
			fFresh = false;
			fShowProblems = false;
			_Update();
			break;
		case kActionBackspace:
		{
			BString line = _Line();
			if (line.Length() > 0) {
				// remove a whole character, which may take several bytes
				int32 length = line.Length();
				int32 cut = length - 1;
				while (cut > 0 && (static_cast<uint8>(line.ByteAt(cut)) & 0xC0) == 0x80)
					cut--;
				line.Truncate(cut);
				_SetLine(line.String());
				fFresh = false;
				fShowProblems = false;
				_Update();
			}
			break;
		}
		case kActionEquals:
			_Keep();
			break;
		case kActionNegate:
			_Negate();
			break;
		case kActionReciprocal:
			_Wrap("1/(", ")");
			break;
		case kActionAbsolute:
			_Wrap("abs(", ")");
			break;
		case kActionDegrees:
			_SetDegrees(true);
			break;
		case kActionRadians:
			_SetDegrees(false);
			break;
	}
	fLine->MakeFocus(true);
}


// Types at the cursor. A fresh answer that is on the line is replaced by what is typed, unless
// it is an operator or the like, which goes on from the answer.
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
			fLine->TextView()->SetText("");
		fFresh = false;
	}
	fLine->TextView()->Insert(text);
	_Remember();
	fLine->MakeFocus(true);
	fShowProblems = false;
	_Update();
}


void
CalculatorWindow::_Wrap(const char* before, const char* after)
{
	BString line = _Line();
	if (line.Length() == 0)
		return;
	BString wrapped(before);
	wrapped << line << after;
	_SetLine(wrapped.String());
	fFresh = false;
	fShowProblems = false;
	_Update();
}


void
CalculatorWindow::_Negate()
{
	BString line = _Line();
	if (line.Length() == 0)
		return;
	static const char* const kMinus = "\xE2\x88\x92";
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


// Enter: keep the line. A good answer goes into the history and onto the line, ready for more.
void
CalculatorWindow::_Keep()
{
	BString line = _Line();
	if (line.Length() == 0)
		return;
	double result;
	std::string error;
	if (!fCalculation.Evaluate(line.String(), &result, &error, true)) {
		fShowProblems = true;
		_Show("", true);
		fStatus->SetText(error.c_str());
		return;
	}
	BString answer(Calculation::Format(result).c_str());
	BString entry(line);
	entry << "  =  " << answer;
	fHistory->AddItem(new BStringItem(entry.String()), 0);
	fHistoryResults.insert(fHistoryResults.begin(), answer);
	while (fHistory->CountItems() > 200) {
		delete fHistory->RemoveItem(fHistory->CountItems() - 1);
		fHistoryResults.pop_back();
	}
	_SetLine(answer.String());
	fFresh = true;
	fShowProblems = false;
	_FillVariables();
	_Show(answer.String(), false);
}


// The answer as the line stands, without keeping anything
void
CalculatorWindow::_Update()
{
	BString line = _Line();
	if (line.Length() == 0) {
		_Show("0", false);
		return;
	}
	double result;
	std::string error;
	if (fCalculation.Evaluate(line.String(), &result, &error, false)) {
		_Show(Calculation::Format(result).c_str(), false);
		return;
	}
	// a line that is not finished yet is not a mistake
	_Show("", fShowProblems);
	fStatus->SetText(fShowProblems ? error.c_str() : "");
}


void
CalculatorWindow::_Show(const char* result, bool problem)
{
	fResult->SetText(result);
	if (!problem)
		fStatus->SetText("");
}


void
CalculatorWindow::_SetSecond(bool second)
{
	fSecond = second;
	for (int32 i = 0; i < kKeyCount; i++) {
		const KeyDefinition& key = kKeys[i];
		if (key.alternate != NULL)
			fKeyViews[i]->SetLabel(second ? key.alternate : key.label);
		if (key.action == kActionSecond)
			fKeyViews[i]->SetActive(second);
	}
}


void
CalculatorWindow::_SetDegrees(bool degrees)
{
	fCalculation.SetDegrees(degrees);
	for (int32 i = 0; i < kKeyCount; i++) {
		if (kKeys[i].action == kActionDegrees)
			fKeyViews[i]->SetActive(degrees);
		else if (kKeys[i].action == kActionRadians)
			fKeyViews[i]->SetActive(!degrees);
	}
	_Update();
}


void
CalculatorWindow::_FillVariables()
{
	while (fVariables->CountItems() > 0)
		delete fVariables->RemoveItem(static_cast<int32>(0));
	fVariableNames.clear();

	BString entry("ans  =  ");
	entry << Calculation::Format(fCalculation.Answer()).c_str();
	fVariables->AddItem(new BStringItem(entry.String()));
	fVariableNames.push_back("ans");

	const std::map<std::string, double>& variables = fCalculation.Variables();
	for (std::map<std::string, double>::const_iterator it = variables.begin();
		it != variables.end(); ++it) {
		BString line(it->first.c_str());
		line << "  =  " << Calculation::Format(it->second).c_str();
		fVariables->AddItem(new BStringItem(line.String()));
		fVariableNames.push_back(it->first.c_str());
	}
}


BString
CalculatorWindow::_Line() const
{
	return BString(fLine->Text());
}


void
CalculatorWindow::_SetLine(const char* text)
{
	fLine->TextView()->SetText(text);
	int32 length = fLine->TextView()->TextLength();
	fLine->TextView()->Select(length, length);
	_Remember();
}


void
CalculatorWindow::_Remember()
{
	fKnownText = _Line();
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
