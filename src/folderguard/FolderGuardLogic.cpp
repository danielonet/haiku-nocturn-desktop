/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "FolderGuardLogic.h"

#include <string.h>


bool
IsFolderWindowTitle(const char* title, const char* desktop)
{
	return title != NULL && title[0] == '/'
		&& (desktop == NULL || strcmp(title, desktop) != 0);
}
