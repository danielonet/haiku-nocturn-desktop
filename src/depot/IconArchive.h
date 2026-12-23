/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef ICON_ARCHIVE_H
#define ICON_ARCHIVE_H


#include <map>
#include <string>

#include <String.h>
#include <SupportDefs.h>


class BBitmap;


// The depot server's archive of package icons: a tar with a vector icon at hicn/<package>/icon.hvif
// for the packages that have one.
class IconArchive {
public:
								IconArchive();

			status_t			Load(const char* path);
			// the contents of a tar, for a test
			status_t			SetTo(const BString& tar);

			bool				HasIcon(const char* name) const;
			// A bitmap of size by size pixels for the package, or NULL. The caller deletes it.
			BBitmap*			CreateIcon(const char* name, int32 size) const;

private:
			struct Entry {
				size_t	offset;
				size_t	length;
			};

			BString				fData;
			std::map<std::string, Entry>	fEntries;
};


#endif	// ICON_ARCHIVE_H
