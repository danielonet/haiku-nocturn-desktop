/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "ApplyArguments.h"

#include <stdlib.h>
#include <string.h>


namespace Nocturne {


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
	if (argc > 2 && strcmp(argv[1], "fonts") == 0) {
		request.action = kApplyFonts;
		request.fontSet = atoi(argv[2]);
		return request;
	}
	request.action = kApplyPalette;
	request.palette = argv[1];
	if (argc > 2)
		request.accent = argv[2];
	return request;
}


}	// namespace Nocturne
