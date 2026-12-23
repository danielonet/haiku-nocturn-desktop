/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PackageCatalog.h"

#include <Json.h>
#include <DataIO.h>

#include "DepotFetch.h"
#include "NocturneWeatherParse.h"
#include "PackageFilter.h"


using BPrivate::BJson;


namespace {

// What is read of one version of a package.
struct VersionBuffer {
	VersionBuffer()
		:
		revision(-1),
		size(0),
		modified(0)
	{
	}

	BString		architecture;
	BString		major;
	BString		minor;
	BString		micro;
	BString		title;
	BString		summary;
	BString		description;
	int32		revision;
	int64		size;
	int64		modified;
};


// Reads the list as the parser finds the pieces, so the 9 MB of it are never held as a tree. The
// shape is {"items": [{"name": ..., "pkgCategories": [{"code": ...}], "pkgVersions": [{...}]}]}:
// the depth and the name each container was opened under say where a value belongs.
class CatalogReader : public BJsonEventListener {
public:
	CatalogReader(std::vector<DepotPackage>& packages)
		:
		fPackages(packages),
		fStatus(B_OK),
		fSawItems(false),
		fHaveVersion(false)
	{
	}

	virtual bool Handle(const BJsonEvent& event)
	{
		switch (event.EventType()) {
			case B_JSON_OBJECT_START:
			case B_JSON_ARRAY_START:
				_Open(event.EventType() == B_JSON_OBJECT_START);
				break;

			case B_JSON_OBJECT_END:
			case B_JSON_ARRAY_END:
				_Close(event.EventType() == B_JSON_OBJECT_END);
				break;

			case B_JSON_OBJECT_NAME:
				fName = event.Content();
				break;

			case B_JSON_STRING:
				_Text(event.Content());
				fName = "";
				break;

			case B_JSON_NUMBER:
				_Number(event.ContentDouble());
				fName = "";
				break;

			case B_JSON_TRUE:
			case B_JSON_FALSE:
				_Flag(event.EventType() == B_JSON_TRUE);
				fName = "";
				break;

			default:
				fName = "";
				break;
		}
		return true;
	}

	virtual void HandleError(status_t status, int32 line, const char* message)
	{
		fStatus = status == B_OK ? B_BAD_DATA : status;
	}

	virtual void Complete()
	{
	}

	status_t Status() const
	{
		if (fStatus == B_OK && !fSawItems)
			return B_BAD_DATA;
		return fStatus;
	}

private:
	size_t _Depth() const
	{
		return fNames.size();
	}

	// the container at depth, named by the key it was found under
	bool _In(size_t depth, const char* name) const
	{
		return _Depth() >= depth && fNames[depth - 1] == name;
	}

	void _Open(bool isObject)
	{
		fNames.push_back(fName);
		fName = "";
		if (isObject && _Depth() == 3 && _In(2, "items")) {
			fItem = DepotPackage();
			fHaveVersion = false;
			fSawItems = true;
		} else if (isObject && _Depth() == 5 && _In(4, "pkgVersions"))
			fVersion = VersionBuffer();
		else if (!isObject && _Depth() == 2 && _In(2, "items"))
			fSawItems = true;
	}

	void _Close(bool isObject)
	{
		if (isObject && _Depth() == 5 && _In(4, "pkgVersions")) {
			if (!fHaveVersion && fVersion.architecture != "source")
				_TakeVersion();
		} else if (isObject && _Depth() == 3 && _In(2, "items")) {
			if (fItem.name.Length() > 0 && fHaveVersion) {
				fItem.kind = KindOf(fItem.name.String(), fItem.desktop,
					fItem.category.Length() > 0);
				BString searchable(fItem.title);
				searchable << " " << fItem.name << " " << fItem.summary;
				fItem.searchText = Nocturne::FoldText(searchable.String());
				fPackages.push_back(fItem);
			}
		}
		if (!fNames.empty())
			fNames.pop_back();
	}

	// the first version that is not source is the one the machine can install
	void _TakeVersion()
	{
		fHaveVersion = true;
		fItem.title = fVersion.title.Length() > 0 ? fVersion.title : fItem.name;
		fItem.summary = fVersion.summary;
		fItem.description = fVersion.description;
		fItem.size = fVersion.size;
		fItem.modified = fVersion.modified;

		BString text(fVersion.major);
		if (fVersion.minor.Length() > 0)
			text << "." << fVersion.minor;
		if (fVersion.micro.Length() > 0)
			text << "." << fVersion.micro;
		if (fVersion.revision >= 0)
			text << "-" << fVersion.revision;
		fItem.version = text;
	}

	void _Text(const char* text)
	{
		if (_Depth() == 3 && _In(2, "items")) {
			if (fName == "name")
				fItem.name = text;
		} else if (_Depth() == 5 && _In(4, "pkgCategories")) {
			if (fName == "code" && fItem.category.Length() == 0)
				fItem.category = text;
		} else if (_Depth() == 5 && _In(4, "pkgVersions")) {
			if (fName == "architectureCode")
				fVersion.architecture = text;
			else if (fName == "major")
				fVersion.major = text;
			else if (fName == "minor")
				fVersion.minor = text;
			else if (fName == "micro")
				fVersion.micro = text;
			else if (fName == "title")
				fVersion.title = text;
			else if (fName == "summary")
				fVersion.summary = text;
			else if (fName == "description")
				fVersion.description = text;
		}
	}

	void _Number(double number)
	{
		if (_Depth() == 3 && _In(2, "items")) {
			if (fName == "prominenceOrdering")
				fItem.prominence = static_cast<int32>(number);
			else if (fName == "derivedRating")
				fItem.rating = static_cast<float>(number);
			else if (fName == "derivedRatingSampleSize")
				fItem.ratingCount = static_cast<int32>(number);
		} else if (_Depth() == 5 && _In(4, "pkgVersions")) {
			if (fName == "revision")
				fVersion.revision = static_cast<int32>(number);
			else if (fName == "payloadLength")
				fVersion.size = static_cast<int64>(number);
			else if (fName == "modifyTimestamp")
				fVersion.modified = static_cast<int64>(number / 1000);
		}
	}

	void _Flag(bool value)
	{
		if (_Depth() == 3 && _In(2, "items")) {
			if (fName == "isDesktop")
				fItem.desktop = value;
			else if (fName == "isNativeDesktop")
				fItem.nativeDesktop = value;
		}
	}

	std::vector<DepotPackage>&	fPackages;
	std::vector<BString>		fNames;
	BString						fName;
	DepotPackage				fItem;
	VersionBuffer				fVersion;
	status_t					fStatus;
	bool						fSawItems;
	bool						fHaveVersion;
};

}	// namespace


PackageCatalog::PackageCatalog()
{
}


status_t
PackageCatalog::LoadFile(const char* path)
{
	BString json;
	status_t status = Nocturne::ReadGzipFile(path, json);
	if (status != B_OK)
		return status;
	return ParseJson(json);
}


status_t
PackageCatalog::ParseJson(const BString& json)
{
	fPackages.clear();
	CatalogReader reader(fPackages);
	BMemoryIO data(json.String(), json.Length());
	BJson::Parse(&data, &reader);
	if (reader.Status() != B_OK)
		fPackages.clear();
	return reader.Status();
}


int32
PackageCatalog::CountPackages() const
{
	return static_cast<int32>(fPackages.size());
}


const DepotPackage&
PackageCatalog::PackageAt(int32 index) const
{
	return fPackages[index];
}


const std::vector<DepotPackage>&
PackageCatalog::Packages() const
{
	return fPackages;
}
