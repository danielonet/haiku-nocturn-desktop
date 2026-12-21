/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_FORMAT_H
#define NOCTURNE_FORMAT_H


#include <String.h>


namespace Nocturne {

// A size for people: "512 B", "1.5 KiB", "3.2 GiB". There is no unit above TiB.
BString FormatBytes(double bytes);

}	// namespace Nocturne


#endif	// NOCTURNE_FORMAT_H
