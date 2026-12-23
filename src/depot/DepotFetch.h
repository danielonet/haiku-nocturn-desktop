/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DEPOT_FETCH_H
#define DEPOT_FETCH_H


#include <Path.h>
#include <String.h>
#include <SupportDefs.h>


namespace Nocturne {

// The depot server's files: all packages of HaikuPorts for this machine, and every package icon.
extern const char* const kDepotPackagesUrl;
extern const char* const kDepotIconsUrl;

// The folder for what is downloaded, made when it is not there.
status_t DepotCacheFolder(BPath& folder);

// Downloads url to file, unless the file is there and younger than maxAgeSeconds and force is
// false. A download that fails leaves an older file as it was.
status_t FetchFile(const char* url, const char* file, int32 maxAgeSeconds, bool force);

// The whole file, unzipped when it is gzipped.
status_t ReadGzipFile(const char* path, BString& contents);

}	// namespace Nocturne


#endif	// DEPOT_FETCH_H
