/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ApplyArguments.h"

#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "NocturnePalette.h"


namespace Nocturne {


static bool
IsPaletteName(const char* name)
{
	return strcasecmp(name, "dark") == 0 || strcasecmp(name, "sepia") == 0
		|| strcasecmp(name, "dracula") == 0;
}


static bool
IsAccentName(const char* name)
{
	for (int32 i = 0; i < 7; i++) {
		if (strcasecmp(name, kAccentNames[i]) == 0)
			return true;
	}
	return false;
}


// A whole number of digits only: atoi() makes 0 of "abc" and 2 of "2x".
static bool
IsNumber(const char* text)
{
	if (*text == '\0')
		return false;
	for (const char* c = text; *c != '\0'; c++) {
		if (*c < '0' || *c > '9')
			return false;
	}
	return true;
}


ApplyRequest
ParseApplyArguments(int argc, const char* const* argv)
{
	ApplyRequest request;
	request.action = kApplySaved;
	request.fontSet = 0;
	if (argc < 2)
		return request;

	if (strcmp(argv[1], "stock") == 0) {
		request.action = kApplyStock;
		return request;
	}
	if (strcmp(argv[1], "saver") == 0) {
		request.action = kApplySaver;
		return request;
	}
	request.action = kApplyInvalid;
	if (strcmp(argv[1], "fonts") == 0) {
		if (argc < 3 || !IsNumber(argv[2])) {
			request.problem = "fonts needs the number of a font set";
			return request;
		}
		request.action = kApplyFonts;
		request.fontSet = atoi(argv[2]);
		return request;
	}
	if (!IsPaletteName(argv[1])) {
		request.problem << "unknown palette '" << argv[1] << "'";
		return request;
	}
	if (argc > 2 && !IsAccentName(argv[2])) {
		request.problem << "unknown accent '" << argv[2] << "'";
		return request;
	}
	request.action = kApplyPalette;
	request.palette = argv[1];
	if (argc > 2)
		request.accent = argv[2];
	return request;
}


}	// namespace Nocturne
