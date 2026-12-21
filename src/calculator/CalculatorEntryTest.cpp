/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks what the calculator keys do to the line: `make test`, then ./CalculatorEntryTest.


#include "CalculatorEntry.h"

#include <string.h>

#include "NocturneTest.h"


static int32
KeyIndex(const char* label)
{
	for (int32 i = 0; i < kKeyCount; i++) {
		if (strcmp(kKeys[i].label, label) == 0)
			return i;
	}
	return -1;
}


static void
Type(CalculatorEntry& entry, const char* labels)
{
	// every character of "labels" is a key, except that a space is skipped
	for (const char* label = labels; *label != '\0'; label++) {
		if (*label == ' ')
			continue;
		char text[2] = {*label, '\0'};
		entry.Press(KeyIndex(text));
	}
}


static std::string
Answer(CalculatorEntry& entry)
{
	std::string result;
	std::string problem;
	entry.Preview(&result, &problem);
	return result;
}


static void
TestInsertAndBackspace()
{
	CalculatorEntry entry;
	NOCTURNE_CHECK_STRING(entry.Line(), "");
	NOCTURNE_CHECK_STRING(Answer(entry), "0");

	Type(entry, "12");
	entry.Press(KeyIndex("+"));
	Type(entry, "30");
	NOCTURNE_CHECK_STRING(entry.Line(), "12+30");
	NOCTURNE_CHECK_STRING(Answer(entry), "42");

	entry.Backspace();
	NOCTURNE_CHECK_STRING(entry.Line(), "12+3");

	// a character that takes several bytes goes as a whole
	entry.Press(KeyIndex("\xC3\xB7"));
	NOCTURNE_CHECK_STRING(entry.Line(), "12+3\xC3\xB7");
	entry.Backspace();
	NOCTURNE_CHECK_STRING(entry.Line(), "12+3");

	entry.ClearLine();
	entry.Backspace();
	NOCTURNE_CHECK_STRING(entry.Line(), "");

	NOCTURNE_CHECK(!entry.Press(-1));
	NOCTURNE_CHECK(!entry.Press(kKeyCount));
}


static void
TestKeep()
{
	CalculatorEntry entry;
	std::string error;
	NOCTURNE_CHECK(entry.Keep(&error));
	NOCTURNE_CHECK_STRING(entry.Line(), "");

	Type(entry, "2");
	entry.Press(KeyIndex("+"));
	Type(entry, "3");
	NOCTURNE_CHECK(entry.Keep(&error));
	NOCTURNE_CHECK_STRING(entry.Line(), "5");

	// an operator goes on from the answer, a digit starts a new line
	entry.Press(KeyIndex("\xC3\x97"));
	Type(entry, "4");
	NOCTURNE_CHECK_STRING(entry.Line(), "5\xC3\x97" "4");
	NOCTURNE_CHECK(entry.Keep(&error));
	NOCTURNE_CHECK_STRING(entry.Line(), "20");
	Type(entry, "7");
	NOCTURNE_CHECK_STRING(entry.Line(), "7");

	// the answer is "ans" for the next line
	entry.ClearLine();
	entry.Press(KeyIndex("Ans"));
	entry.Press(KeyIndex("+"));
	Type(entry, "1");
	NOCTURNE_CHECK_STRING(Answer(entry), "21");

	// a mistake is only shown after Enter, until the line changes
	entry.ClearLine();
	Type(entry, "2");
	entry.Press(KeyIndex("+"));
	std::string result;
	std::string problem;
	entry.Preview(&result, &problem);
	NOCTURNE_CHECK_STRING(problem, "");
	NOCTURNE_CHECK(!entry.Keep(&error));
	NOCTURNE_CHECK(!error.empty());
	entry.Preview(&result, &problem);
	NOCTURNE_CHECK_STRING(result, "");
	NOCTURNE_CHECK(!problem.empty());
	NOCTURNE_CHECK_STRING(entry.Line(), "2+");
	Type(entry, "1");
	entry.Preview(&result, &problem);
	NOCTURNE_CHECK_STRING(problem, "");
	NOCTURNE_CHECK_STRING(result, "3");

	// the Enter key does the same
	entry.Press(KeyIndex("ENTER"));
	NOCTURNE_CHECK_STRING(entry.Line(), "3");
}


static void
TestNegate()
{
	CalculatorEntry entry;
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "");

	Type(entry, "5");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "\xE2\x88\x92(5)");
	NOCTURNE_CHECK_STRING(Answer(entry), "-5");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "5");

	// a minus in front of a plain number is taken off
	entry.ClearLine();
	entry.Insert("\xE2\x88\x92" "5");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "5");

	// a line with more in it gets a bracket, and its value changes sign
	entry.ClearLine();
	entry.Insert("\xE2\x88\x92" "5-3");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "\xE2\x88\x92(\xE2\x88\x92" "5-3)");
	NOCTURNE_CHECK_STRING(Answer(entry), "8");

	entry.ClearLine();
	entry.Insert("\xE2\x88\x92" "5\xE2\x88\x92" "3");
	entry.Negate();
	NOCTURNE_CHECK_STRING(Answer(entry), "8");

	// the minus bracket is not around the whole line
	entry.ClearLine();
	entry.Insert("\xE2\x88\x92(1)+(2)");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "\xE2\x88\x92(\xE2\x88\x92(1)+(2))");
	NOCTURNE_CHECK_STRING(Answer(entry), "-1");

	entry.ClearLine();
	entry.Insert("\xE2\x88\x92(1+2)");
	entry.Negate();
	NOCTURNE_CHECK_STRING(entry.Line(), "1+2");

	// an answer that is on the line can be negated, and what comes next replaces nothing
	entry.ClearLine();
	Type(entry, "6");
	std::string error;
	entry.Keep(&error);
	entry.Negate();
	Type(entry, "1");
	NOCTURNE_CHECK_STRING(entry.Line(), "\xE2\x88\x92(6)1");
}


static void
TestMemory()
{
	CalculatorEntry entry;
	NOCTURNE_CHECK(entry.MemoryValue() == 0);

	Type(entry, "8");
	entry.Press(KeyIndex("M+"));
	NOCTURNE_CHECK(entry.MemoryValue() == 8);
	entry.Press(KeyIndex("M+"));
	NOCTURNE_CHECK(entry.MemoryValue() == 16);
	entry.Press(KeyIndex("M-"));
	NOCTURNE_CHECK(entry.MemoryValue() == 8);

	// with nothing typed, the memory keys use the last answer
	entry.ClearLine();
	std::string error;
	Type(entry, "5");
	entry.Keep(&error);
	entry.ClearLine();
	entry.Press(KeyIndex("M+"));
	NOCTURNE_CHECK(entry.MemoryValue() == 13);

	// a line that is not finished leaves the memory alone
	entry.ClearLine();
	Type(entry, "2");
	entry.Press(KeyIndex("+"));
	entry.Press(KeyIndex("M+"));
	NOCTURNE_CHECK(entry.MemoryValue() == 13);
	entry.Press(KeyIndex("M-"));
	NOCTURNE_CHECK(entry.MemoryValue() == 13);

	entry.ClearLine();
	entry.Press(KeyIndex("MR"));
	NOCTURNE_CHECK_STRING(entry.Line(), "13");

	entry.Press(KeyIndex("MC"));
	NOCTURNE_CHECK(entry.MemoryValue() == 0);
}


static void
TestClear()
{
	CalculatorEntry entry;
	std::string error;
	Type(entry, "4");
	entry.Press(KeyIndex("M+"));
	entry.Press(KeyIndex("x\xC2\xB2"));
	NOCTURNE_CHECK_STRING(entry.Line(), "4^2");

	// C takes the line away and keeps the rest
	NOCTURNE_CHECK(!entry.Press(KeyIndex("C/AC")));
	NOCTURNE_CHECK_STRING(entry.Line(), "");
	NOCTURNE_CHECK(entry.MemoryValue() == 4);

	// with an empty line it is AC: the memory and the names go too
	entry.Insert("x=4");
	NOCTURNE_CHECK(entry.Keep(&error));
	entry.ClearLine();
	entry.Insert("x");
	NOCTURNE_CHECK_STRING(Answer(entry), "4");
	entry.ClearLine();
	NOCTURNE_CHECK(entry.Press(KeyIndex("C/AC")));
	NOCTURNE_CHECK(entry.MemoryValue() == 0);
	entry.Insert("x");
	NOCTURNE_CHECK_STRING(Answer(entry), "");
}


static void
TestSwitches()
{
	CalculatorEntry entry;
	NOCTURNE_CHECK(!entry.Second());
	NOCTURNE_CHECK(!entry.Hyperbolic());
	NOCTURNE_CHECK(entry.Degrees());

	// 2nd and hyp change what the keys type
	NOCTURNE_CHECK(entry.Press(KeyIndex("2nd")));
	NOCTURNE_CHECK(entry.Second());
	entry.Press(KeyIndex("sin"));
	NOCTURNE_CHECK_STRING(entry.Line(), "asin(");
	entry.ClearLine();
	entry.Press(KeyIndex("hyp"));
	NOCTURNE_CHECK(entry.Hyperbolic());
	entry.Press(KeyIndex("sin"));
	NOCTURNE_CHECK_STRING(entry.Line(), "asinh(");
	entry.ClearLine();

	entry.Press(KeyIndex("2nd"));
	NOCTURNE_CHECK(!entry.Second());
	entry.Press(KeyIndex("cos"));
	NOCTURNE_CHECK_STRING(entry.Line(), "cosh(");
	entry.ClearLine();
	entry.Press(KeyIndex("hyp"));

	// a key without another form types the same
	entry.Press(KeyIndex("2nd"));
	entry.Press(KeyIndex("x^y"));
	NOCTURNE_CHECK_STRING(entry.Line(), "^");
	entry.ClearLine();
	entry.Press(KeyIndex("2nd"));

	// Mode turns degrees into radians and back
	NOCTURNE_CHECK(entry.Press(KeyIndex("Mode")));
	NOCTURNE_CHECK(!entry.Degrees());
	entry.SetDegrees(true);
	NOCTURNE_CHECK(entry.Degrees());
}


static void
TestOtherKeys()
{
	CalculatorEntry entry;
	// a key that wraps the line, a key with a different text, and the negate key
	Type(entry, "9");
	entry.Press(KeyIndex("+/-"));
	NOCTURNE_CHECK_STRING(entry.Line(), "\xE2\x88\x92(9)");
	entry.ClearLine();

	entry.Press(KeyIndex("\xE2\x88\x9A"));
	NOCTURNE_CHECK_STRING(entry.Line(), "sqrt(");
	Type(entry, "9");
	entry.Press(KeyIndex(")"));
	NOCTURNE_CHECK_STRING(Answer(entry), "3");

	entry.Press(KeyIndex("DEL"));
	NOCTURNE_CHECK_STRING(entry.Line(), "sqrt(9");

	// 2nd on the second row
	entry.ClearLine();
	entry.Press(KeyIndex("2nd"));
	entry.Press(KeyIndex("log"));
	NOCTURNE_CHECK_STRING(entry.Line(), "10^");
	entry.Press(KeyIndex("2nd"));
}


static void
TestPasteLine()
{
	NOCTURNE_CHECK_STRING(CalculatorEntry::PasteLine("1+2", 3), "1+2");
	NOCTURNE_CHECK_STRING(CalculatorEntry::PasteLine("1+\n2\t*3", 7), "1+ 2 *3");
	NOCTURNE_CHECK_STRING(CalculatorEntry::PasteLine("12345", 3), "123");
	NOCTURNE_CHECK_STRING(CalculatorEntry::PasteLine("", 0), "");
}


int
main()
{
	TestInsertAndBackspace();
	TestKeep();
	TestNegate();
	TestMemory();
	TestClear();
	TestSwitches();
	TestOtherKeys();
	TestPasteLine();
	return NocturneTestResult();
}
