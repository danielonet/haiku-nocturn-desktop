/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorWindow.h"

#include <Application.h>
#include <AutoLocker.h>
#include <Clipboard.h>
#include <GridLayout.h>
#include <LayoutBuilder.h>
#include <Message.h>

#include "CalculatorColors.h"
#include "NocturneScreenFit.h"


using namespace Nocturne;


CalculatorWindow::CalculatorWindow()
	:
	BWindow(BRect(120, 90, 500, 560), "Calculator", B_TITLED_WINDOW,
		B_NOT_ZOOMABLE | B_NOT_RESIZABLE | B_AUTO_UPDATE_SIZE_LIMITS | B_QUIT_ON_WINDOW_CLOSE),
	fSettings("calculator")
{
	fSettings.Load();
	fEntry.SetDegrees(fSettings.Get("angle", "degrees") != "radians");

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

	Nocturne::FitWindowToScreen(this);
}


CalculatorWindow::~CalculatorWindow()
{
}


bool
CalculatorWindow::QuitRequested()
{
	fSettings.SetInt("left", static_cast<int32>(Frame().left));
	fSettings.SetInt("top", static_cast<int32>(Frame().top));
	fSettings.Set("angle", fEntry.Degrees() ? "degrees" : "radians");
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
			if (message->FindString("text", &text) == B_OK) {
				fEntry.Insert(text);
				_Update();
			}
			break;
		}

		case kMsgBackspace:
			fEntry.Backspace();
			_Update();
			break;

		case kMsgEnter:
			_Keep();
			break;

		case kMsgClear:
			fEntry.ClearLine();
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
	if (fEntry.Press(index))
		_UpdateKeys();
	_Update();
	fDisplay->MakeFocus(true);
}


// Enter: a good answer goes onto the line, ready for more. A mistake is shown on the display.
void
CalculatorWindow::_Keep()
{
	std::string error;
	fEntry.Keep(&error);
	_Update();
}


void
CalculatorWindow::_Update()
{
	fDisplay->SetExpression(fEntry.Line().c_str());
	fDisplay->SetBadges(fEntry.Second(), fEntry.Degrees(), fEntry.Hyperbolic(),
		fEntry.MemoryValue() != 0);

	BString status("Mode: ");
	status << (fEntry.Degrees() ? "Degree" : "Radian") << "  -  Memory: "
		<< Calculation::Format(fEntry.MemoryValue()).c_str();
	fStatus->SetText(status.String());

	std::string result;
	std::string problem;
	fEntry.Preview(&result, &problem);
	fDisplay->SetProblem(problem.c_str());
	fDisplay->SetResult(result.c_str());
}


// The labels of the keys that change with 2nd, and the lit state of 2nd and hyp.
void
CalculatorWindow::_UpdateKeys()
{
	for (int32 i = 0; i < kKeyCount; i++) {
		const KeyDefinition& key = kKeys[i];
		if (key.alternate != NULL || key.hyperbolic) {
			BString label(fEntry.Second() && key.alternate != NULL ? key.alternate : key.label);
			if (fEntry.Hyperbolic() && key.hyperbolic)
				label << "h";
			fKeyViews[i]->SetLabel(label.String());
		}
		if (key.action == kActionSecond)
			fKeyViews[i]->SetActive(fEntry.Second());
		else if (key.action == kActionHyperbolic)
			fKeyViews[i]->SetActive(fEntry.Hyperbolic());
	}
}


void
CalculatorWindow::_Copy()
{
	double value;
	if (!fEntry.CurrentValue(&value))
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
	std::string pasted = CalculatorEntry::PasteLine(text, length);
	locker.Unlock();
	fEntry.Insert(pasted.c_str());
	_Update();
}
