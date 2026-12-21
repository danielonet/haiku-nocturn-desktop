/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INSTALL_OUTPUT_H
#define INSTALL_OUTPUT_H


#include <String.h>


// Takes one character of what pkgman prints. The color and cursor sequences it may print are
// dropped, the other characters go to "line". "escape" holds the state between calls and starts
// at 0: 0 is plain text, 1 after ESC, 2 inside a [ sequence up to its final letter. Returns true
// when the character ends the line: a newline, a carriage return (pkgman redraws its progress
// with them) or the end of the output (EOF).
bool FeedInstallOutput(int character, int32& escape, BString& line);

// The number in front of the first "%" of the line, if there is one.
bool ProgressPercent(const BString& line, float* percent);


#endif	// INSTALL_OUTPUT_H
