/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CALCULATOR_KEYS_H
#define CALCULATOR_KEYS_H


#include <SupportDefs.h>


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

extern const KeyDefinition kKeys[];
static const int32 kKeyCount = 41;

static const char* const kMinus = "\xE2\x88\x92";


#endif	// CALCULATOR_KEYS_H
