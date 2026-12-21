/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NETWORK_CARDS_H
#define NETWORK_CARDS_H


#include <vector>

#include "Card.h"


std::vector<Card> BuildInterfaceCards();
std::vector<Card> BuildNameCards();
std::vector<Card> BuildServiceCards();
std::vector<Card> BuildWifiCards();


#endif	// NETWORK_CARDS_H
