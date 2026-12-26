/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef APPLY_ARGUMENTS_H
#define APPLY_ARGUMENTS_H


#include <String.h>
#include <SupportDefs.h>


namespace Nocturne {


enum ApplyAction {
	kApplySaved,
	kApplyStock,
	kApplySaver,
	kApplyFonts,
	kApplyPalette,
	kApplyInvalid
};


// What the command line of nocturne_apply asks for.
struct ApplyRequest {
	ApplyAction	action;
	BString		palette;
	BString		accent;
	int32		fontSet;
	BString		problem;
};


// argv[0] is the name of the program, like in main().
ApplyRequest ParseApplyArguments(int argc, const char* const* argv);


}	// namespace Nocturne


#endif	// APPLY_ARGUMENTS_H
