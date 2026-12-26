/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LookArguments.h"

#include <string.h>


namespace Nocturne {


LookRequest
ParseLookArguments(int argc, const char* const* argv)
{
	LookRequest request;
	request.action = kLookInvalid;
	if (argc < 2)
		return request;

	if (strcmp(argv[1], "nocturne") == 0)
		request.action = kLookNocturne;
	else if (strcmp(argv[1], "stock") == 0)
		request.action = kLookStock;
	else if (argc > 2 && strcmp(argv[1], "decorator") == 0)
		request.action = kLookDecorator;
	else if (argc > 2 && strcmp(argv[1], "controllook") == 0)
		request.action = kLookControlLook;
	if (request.action == kLookDecorator || request.action == kLookControlLook)
		request.value = argv[2];
	return request;
}


}	// namespace Nocturne
