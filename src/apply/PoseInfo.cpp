/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PoseInfo.h"

#include <string.h>


namespace Nocturne {


void
StorePosition(char* buffer, ssize_t offset, BPoint where)
{
	memcpy(buffer + offset, &where.x, sizeof(float));
	memcpy(buffer + offset + sizeof(float), &where.y, sizeof(float));
}


void
MakePoseInfo(char* buffer, ino_t folder, BPoint where)
{
	memset(buffer, 0, kPoseInfoSize);
	memcpy(buffer + 8, &folder, sizeof(ino_t));
	StorePosition(buffer, kPoseInfoSize - 8, where);
}


}	// namespace Nocturne
