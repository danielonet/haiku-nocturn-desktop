/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "CardOrder.h"

#include <vector>

#include "NocturneUpdates.h"


using namespace Nocturne;


CardOrder::CardOrder(const std::vector<Card*>& cards, int32 sort)
	:
	fCards(cards),
	fSort(sort)
{
}


bool
CardOrder::operator()(int32 first, int32 second) const
{
	const UpdateItem& a = fCards[first]->item;
	const UpdateItem& b = fCards[second]->item;
	if (fSort == kSortPriority) {
		if (a.needsRestart != b.needsRestart)
			return a.needsRestart;
		if (a.kind != b.kind)
			return Rank(a.kind) < Rank(b.kind);
	} else if (fSort == kSortKind && a.kind != b.kind)
		return Rank(a.kind) < Rank(b.kind);
	return a.name < b.name;
}


int32
CardOrder::Rank(int32 kind)
{
	switch (kind) {
		case kUpdateSystem:
			return 0;
		case kUpdateApplication:
			return 1;
		case kUpdateTool:
			return 2;
		case kUpdateLibrary:
			return 3;
	}
	return 4;
}
