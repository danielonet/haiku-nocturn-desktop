/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconArchive.h"

#include <stdlib.h>
#include <string.h>

#include <Bitmap.h>
#include <IconUtils.h>

#include "DepotFetch.h"


static const size_t kBlock = 512;
static const char* const kPrefix = "hicn/";
static const char* const kSuffix = "/icon.hvif";


IconArchive::IconArchive()
{
}


status_t
IconArchive::Load(const char* path)
{
	BString tar;
	status_t status = Nocturne::ReadGzipFile(path, tar);
	if (status != B_OK)
		return status;
	return SetTo(tar);
}


// Walks the headers of the tar: the name at the start (100 bytes), the size in octal at 124 and
// the kind of entry at 156. An entry's data follows its header, padded to a whole block.
status_t
IconArchive::SetTo(const BString& tar)
{
	fData = tar;
	fEntries.clear();

	size_t length = static_cast<size_t>(fData.Length());
	const char* data = fData.String();
	size_t offset = 0;
	while (offset + kBlock <= length) {
		const char* header = data + offset;
		if (header[0] == '\0')
			break;

		char name[101];
		memcpy(name, header, 100);
		name[100] = '\0';
		char sizeText[13];
		memcpy(sizeText, header + 124, 12);
		sizeText[12] = '\0';
		size_t size = static_cast<size_t>(strtoul(sizeText, NULL, 8));
		char kind = header[156];

		size_t dataOffset = offset + kBlock;
		if (dataOffset + size > length)
			break;

		BString entryName(name);
		int32 prefixLength = strlen(kPrefix);
		int32 suffixLength = strlen(kSuffix);
		if ((kind == '0' || kind == '\0') && entryName.FindFirst(kPrefix) == 0
			&& entryName.FindLast(kSuffix) == entryName.Length() - suffixLength) {
			BString package;
			entryName.CopyInto(package, prefixLength,
				entryName.Length() - prefixLength - suffixLength);
			Entry entry = {dataOffset, size};
			fEntries[package.String()] = entry;
		}
		offset = dataOffset + ((size + kBlock - 1) / kBlock) * kBlock;
	}
	return B_OK;
}


bool
IconArchive::HasIcon(const char* name) const
{
	return fEntries.count(name) != 0;
}


BBitmap*
IconArchive::CreateIcon(const char* name, int32 size) const
{
	std::map<std::string, Entry>::const_iterator found = fEntries.find(name);
	if (found == fEntries.end())
		return NULL;

	BBitmap* bitmap = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	const uint8* icon = reinterpret_cast<const uint8*>(fData.String()) + found->second.offset;
	if (BIconUtils::GetVectorIcon(icon, found->second.length, bitmap) != B_OK) {
		delete bitmap;
		return NULL;
	}
	return bitmap;
}
