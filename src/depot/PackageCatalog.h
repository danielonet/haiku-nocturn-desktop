/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PACKAGE_CATALOG_H
#define PACKAGE_CATALOG_H


#include <vector>

#include <String.h>
#include <SupportDefs.h>

#include "DepotPackage.h"


// The depot server's list of packages, read from its JSON. Packages that only exist as source
// are left out.
class PackageCatalog {
public:
								PackageCatalog();

			// a gzipped or plain JSON file
			status_t			LoadFile(const char* path);
			status_t			ParseJson(const BString& json);

			int32				CountPackages() const;
			const DepotPackage&	PackageAt(int32 index) const;
			const std::vector<DepotPackage>&	Packages() const;

private:
			std::vector<DepotPackage>	fPackages;
};


#endif	// PACKAGE_CATALOG_H
