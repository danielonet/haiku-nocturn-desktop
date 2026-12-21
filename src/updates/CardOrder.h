/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CARD_ORDER_H
#define CARD_ORDER_H


#include <vector>

#include "UpdatesDefs.h"


struct CardOrder {
	CardOrder(const std::vector<Card*>& cards, int32 sort);
	bool operator()(int32 first, int32 second) const;

private:
	static int32 Rank(int32 kind);

	const std::vector<Card*>& fCards;
	int32 fSort;
};


#endif	// CARD_ORDER_H
