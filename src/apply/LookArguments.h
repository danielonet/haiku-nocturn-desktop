/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef LOOK_ARGUMENTS_H
#define LOOK_ARGUMENTS_H


#include <String.h>


namespace Nocturne {


enum LookAction {
	kLookNocturne,
	kLookStock,
	kLookDecorator,
	kLookControlLook,
	kLookInvalid
};


// What the command line of nocturne_look asks for. The value is the decorator's name or the
// control look's path of the last two actions.
struct LookRequest {
	LookAction	action;
	BString		value;
};


// argv[0] is the name of the program, like in main().
LookRequest ParseLookArguments(int argc, const char* const* argv);


}	// namespace Nocturne


#endif	// LOOK_ARGUMENTS_H
