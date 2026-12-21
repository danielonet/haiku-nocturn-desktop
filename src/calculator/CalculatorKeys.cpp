/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CalculatorKeys.h"


const KeyDefinition kKeys[] = {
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

static_assert(sizeof(kKeys) / sizeof(kKeys[0]) == kKeyCount,
	"kKeyCount must match kKeys");
