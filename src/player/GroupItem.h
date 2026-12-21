/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef GROUP_ITEM_H
#define GROUP_ITEM_H


#include <ListItem.h>
#include <String.h>
#include <View.h>

#include "PlayerLibrary.h"


class GroupItem : public BListItem {
public:
	GroupItem(GroupKind kind, const BString& name, const BString& detail);
	GroupKind Kind() const;
	const BString& Name() const;
	virtual void DrawItem(BView* owner, BRect frame, bool complete);
	virtual void Update(BView* owner, const BFont* font);

private:
	GroupKind fKind;
	BString fName;
	BString fDetail;
};


#endif	// GROUP_ITEM_H
