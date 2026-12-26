/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef POSE_INFO_H
#define POSE_INFO_H


#include <sys/types.h>

#include <Point.h>
#include <SupportDefs.h>


namespace Nocturne {


// Tracker's pose info: the position is the last 8 bytes (two little endian floats)
const ssize_t kPoseInfoSize = 24;
const ssize_t kExtendedPoseInfoSize = 60;
const ssize_t kExtendedLocationOffset = 32;


// Puts the position into the bytes of a pose info, at the offset, and leaves the rest.
void StorePosition(char* buffer, ssize_t offset, BPoint where);

// The pose info of an item that is about to be moved into a folder: visible, the node of the
// folder the position is for, then the position.
void MakePoseInfo(char* buffer, ino_t folder, BPoint where);


}	// namespace Nocturne


#endif	// POSE_INFO_H
