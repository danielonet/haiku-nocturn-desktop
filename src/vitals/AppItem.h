/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef APP_ITEM_H
#define APP_ITEM_H


#include <ListItem.h>
#include <View.h>

#include "InstalledApps.h"


// A row of the list of installed applications: the name, the version and the size on the disk.
class AppItem : public BListItem {
public:
								AppItem(const InstalledPackage& package);

			const InstalledPackage&	Package() const;
	// the left edge of the version column and the right edge of the size column, for a list of
	// this width
	static	void				ColumnEdges(float width, float* version, float* size);
	virtual	void				DrawItem(BView* owner, BRect frame, bool);

private:
			InstalledPackage	fPackage;
};


// The names of the columns, over the list.
class AppHeader : public BView {
public:
								AppHeader();
	virtual	void				Draw(BRect);
};


#endif	// APP_ITEM_H
