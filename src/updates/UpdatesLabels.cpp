/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "UpdatesLabels.h"

#include "NocturneUpdates.h"


using namespace Nocturne;


// The names on the tabs.
const char*
TabName(int32 kind)
{
	switch (kind) {
		case kUpdateApplication:
			return "Applications";
		case kUpdateSystem:
			return "System";
		case kUpdateTool:
			return "Tools";
		case kUpdateLibrary:
			return "Libraries & Dev";
	}
	return "Other";
}


// The label in the corner of a card: the kind of package, nothing for the others.
const char*
BadgeName(int32 kind)
{
	switch (kind) {
		case kUpdateApplication:
			return "App";
		case kUpdateSystem:
			return "System";
		case kUpdateTool:
			return "Tools";
		case kUpdateLibrary:
			return "Library";
	}
	return "";
}
