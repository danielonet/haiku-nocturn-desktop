/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotFetch.h"

#include <stdio.h>
#include <sys/stat.h>
#include <time.h>
#include <zlib.h>

#include <Directory.h>
#include <FindDirectory.h>


namespace Nocturne {

const char* const kDepotPackagesUrl
	= "https://depot.haiku-os.org/__pkg/all-haikuports_x86_64-en.json.gz";
const char* const kDepotIconsUrl = "https://depot.haiku-os.org/__pkgicon/all.tar.gz";


status_t
DepotCacheFolder(BPath& folder)
{
	status_t status = find_directory(B_USER_CACHE_DIRECTORY, &folder, true);
	if (status != B_OK)
		return status;
	status = folder.Append("Nocturne/Depot");
	if (status != B_OK)
		return status;
	return create_directory(folder.Path(), 0755);
}


status_t
FetchFile(const char* url, const char* file, int32 maxAgeSeconds, bool force)
{
	struct stat information;
	bool exists = stat(file, &information) == 0;
	if (exists && !force && difftime(time(NULL), information.st_mtime) < maxAgeSeconds)
		return B_OK;

	// the url and the paths are made here and hold no quotes
	BString partial(file);
	partial << ".part";
	BString command("curl -sL -f -m 300 -A 'Nocturne-Desktop' -o '");
	command << partial << "' '" << url << "'";
	FILE* pipe = popen(command.String(), "r");
	if (pipe == NULL)
		return B_ERROR;
	int result = pclose(pipe);
	if (result != 0) {
		remove(partial.String());
		return B_ERROR;
	}
	if (rename(partial.String(), file) != 0)
		return B_ERROR;
	return B_OK;
}


status_t
ReadGzipFile(const char* path, BString& contents)
{
	contents.SetTo("");
	// gzread passes a file that is not gzipped through as it is
	gzFile file = gzopen(path, "rb");
	if (file == NULL)
		return B_ENTRY_NOT_FOUND;

	// LockBuffer() makes the string as long as the buffer, so the length is kept apart
	static const int32 kChunk = 1 << 20;
	int32 length = 0;
	for (;;) {
		char* buffer = contents.LockBuffer(length + kChunk);
		int count = gzread(file, buffer + length, kChunk);
		length += count > 0 ? count : 0;
		contents.UnlockBuffer(length);
		if (count < 0) {
			gzclose(file);
			return B_IO_ERROR;
		}
		if (count == 0)
			break;
	}
	gzclose(file);
	return B_OK;
}

}	// namespace Nocturne
