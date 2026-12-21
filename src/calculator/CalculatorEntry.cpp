/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorEntry.h"

#include <string.h>


using namespace Nocturne;


static const char* const kMinusSign = "\xE2\x88\x92";


static bool
StartsWith(const std::string& text, const char* prefix)
{
	return text.compare(0, strlen(prefix), prefix) == 0;
}


// Whether the bracket that opens at "open" is closed by the last character of the text
static bool
BracketClosesAtEnd(const std::string& text, size_t open)
{
	int32 depth = 0;
	for (size_t i = open; i < text.length(); i++) {
		if (text[i] == '(')
			depth++;
		else if (text[i] == ')') {
			depth--;
			if (depth == 0)
				return i == text.length() - 1;
		}
	}
	return false;
}


CalculatorEntry::CalculatorEntry()
	:
	fMemory(0),
	fSecond(false),
	fHyperbolic(false),
	fFresh(false),
	fShowProblems(false)
{
}


bool
CalculatorEntry::Press(int32 index)
{
	if (index < 0 || index >= kKeyCount)
		return false;

	const KeyDefinition& key = kKeys[index];
	switch (key.action) {
		case kActionInsert:
		{
			std::string text = key.text;
			if (fSecond && key.alternateText != NULL)
				text = key.alternateText;
			if (fHyperbolic && key.hyperbolic) {
				// sin( becomes sinh(, and asin( becomes asinh(
				size_t bracket = text.rfind('(');
				if (bracket != std::string::npos)
					text.replace(bracket, 1, "h(");
			}
			Insert(text.c_str());
			return false;
		}
		case kActionSecond:
			fSecond = !fSecond;
			return true;
		case kActionHyperbolic:
			fHyperbolic = !fHyperbolic;
			return true;
		case kActionMode:
			fCalculation.SetDegrees(!fCalculation.Degrees());
			return true;
		case kActionClear:
			return Clear();
		case kActionBackspace:
			Backspace();
			return false;
		case kActionEquals:
		{
			std::string error;
			Keep(&error);
			return false;
		}
		case kActionNegate:
			Negate();
			return false;
		case kActionMemoryClear:
		case kActionMemoryRecall:
		case kActionMemoryAdd:
		case kActionMemorySubtract:
			Memory(key.action);
			return false;
	}
	return false;
}


// Types at the end of the line. A fresh answer that is on the line is replaced by what is typed,
// unless it is an operator or the like, which goes on from the answer.
void
CalculatorEntry::Insert(const char* text)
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
			fLine = "";
		fFresh = false;
	}
	fLine += text;
	fShowProblems = false;
}


void
CalculatorEntry::Backspace()
{
	if (fLine.empty())
		return;
	// remove a whole character, which may take several bytes
	size_t cut = fLine.length() - 1;
	while (cut > 0 && (static_cast<uint8>(fLine[cut]) & 0xC0) == 0x80)
		cut--;
	fLine.erase(cut);
	fFresh = false;
	fShowProblems = false;
}


bool
CalculatorEntry::Clear()
{
	bool keysChanged = false;
	if (fLine.empty()) {
		fCalculation.ClearVariables();
		fMemory = 0;
		keysChanged = true;
	}
	ClearLine();
	return keysChanged;
}


void
CalculatorEntry::ClearLine()
{
	fLine = "";
	fFresh = false;
	fShowProblems = false;
}


void
CalculatorEntry::Negate()
{
	if (fLine.empty())
		return;

	std::string line = fLine;
	const size_t signLength = strlen(kMinusSign);
	if (StartsWith(line, "\xE2\x88\x92(") && BracketClosesAtEnd(line, signLength)) {
		// the minus of a bracket around everything: take it off
		line = line.substr(signLength + 1, line.length() - signLength - 2);
	} else if (StartsWith(line, kMinusSign)
		&& line.find_first_of("(+-*/", signLength) == std::string::npos
		&& line.find(kMinusSign, signLength) == std::string::npos
		&& line.find("\xC3\x97") == std::string::npos
		&& line.find("\xC3\xB7") == std::string::npos) {
		// a minus in front of a plain number: take it off
		line = line.substr(signLength);
	} else
		line = std::string(kMinusSign) + "(" + line + ")";

	fLine = line;
	fFresh = false;
	fShowProblems = false;
}


bool
CalculatorEntry::Keep(std::string* error)
{
	if (fLine.empty())
		return true;
	double result;
	if (!fCalculation.Evaluate(fLine.c_str(), &result, error, true)) {
		fShowProblems = true;
		return false;
	}
	fLine = Calculation::Format(result);
	fFresh = true;
	fShowProblems = false;
	return true;
}


void
CalculatorEntry::Memory(KeyAction action)
{
	double value;
	switch (action) {
		case kActionMemoryClear:
			fMemory = 0;
			break;
		case kActionMemoryRecall:
			Insert(Calculation::Format(fMemory).c_str());
			break;
		case kActionMemoryAdd:
			if (CurrentValue(&value))
				fMemory += value;
			break;
		case kActionMemorySubtract:
			if (CurrentValue(&value))
				fMemory -= value;
			break;
		default:
			break;
	}
}


void
CalculatorEntry::Preview(std::string* result, std::string* problem)
{
	*result = "";
	*problem = "";
	if (fLine.empty()) {
		*result = "0";
		return;
	}
	double value;
	std::string error;
	if (fCalculation.Evaluate(fLine.c_str(), &value, &error, false)) {
		*result = Calculation::Format(value);
		return;
	}
	// a line that is not finished yet is not a mistake
	if (fShowProblems)
		*problem = error;
}


bool
CalculatorEntry::CurrentValue(double* value)
{
	if (fLine.empty()) {
		*value = fCalculation.Answer();
		return true;
	}
	std::string error;
	return fCalculation.Evaluate(fLine.c_str(), value, &error, false);
}


/*static*/ std::string
CalculatorEntry::PasteLine(const char* text, int32 length)
{
	std::string line(text, length);
	for (size_t i = 0; i < line.length(); i++) {
		if (line[i] == '\n' || line[i] == '\t')
			line[i] = ' ';
	}
	return line;
}
