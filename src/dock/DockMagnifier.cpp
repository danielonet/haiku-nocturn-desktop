/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockMagnifier.h"

#include <math.h>


// How much of the growth the neighbours get, by their distance from the center.
static const float kNeighbourShare[] = {1, 0.5f, 0.2f};
static const int32 kNeighbourCount = 3;

// How long a tile takes to cover most of the way to its new size.
static const float kEaseSeconds = 0.05f;

// A tile this close to its size is there.
static const float kSnapDistance = 0.2f;


DockMagnifier::DockMagnifier()
	:
	fGrowth(0),
	fCenter(-1)
{
}


void
DockMagnifier::SetGrowth(float growth)
{
	fGrowth = growth > 0 ? growth : 0;
	_Retarget();
}


float
DockMagnifier::Growth() const
{
	return fGrowth;
}


float
DockMagnifier::SlackFor(float growth)
{
	if (growth <= 0)
		return 0;

	// the center once, and each share on both sides
	float total = kNeighbourShare[0];
	for (int32 i = 1; i < kNeighbourCount; i++)
		total += 2 * kNeighbourShare[i];
	return growth * total;
}


void
DockMagnifier::SetSlots(const std::vector<MagnifySlot>& slots)
{
	fSlots = slots;
	// the sizes stay while the tiles are the same, so a rebuild does not make the row jump
	fExtra.resize(slots.size(), 0.0f);
	fTarget.assign(slots.size(), 0.0f);
	if (fCenter >= static_cast<int32>(slots.size()))
		fCenter = -1;
	_Retarget();
}


void
DockMagnifier::SetCenter(int32 index)
{
	if (index < 0 || index >= static_cast<int32>(fSlots.size()) || !fSlots[index].valid
		|| !fSlots[index].grows)
		index = -1;
	fCenter = index;
	_Retarget();
}


int32
DockMagnifier::Center() const
{
	return fCenter;
}


bool
DockMagnifier::Step(float seconds)
{
	float amount = 1 - expf(-seconds / kEaseSeconds);
	bool moving = false;
	for (size_t i = 0; i < fExtra.size(); i++) {
		float distance = fTarget[i] - fExtra[i];
		if (fabsf(distance) < kSnapDistance) {
			fExtra[i] = fTarget[i];
			continue;
		}
		fExtra[i] += distance * amount;
		moving = true;
	}
	return moving;
}


bool
DockMagnifier::IsResting() const
{
	for (size_t i = 0; i < fExtra.size(); i++) {
		if (fExtra[i] != fTarget[i])
			return false;
	}
	return true;
}


// The row keeps its middle where it was: what the tiles gain is shared by both ends. A tile is
// moved by the growth of the tiles before it, less half of all of it.
MagnifiedSlot
DockMagnifier::SlotAt(int32 index) const
{
	MagnifiedSlot slot = {0, 0, 0};
	if (index < 0 || index >= static_cast<int32>(fSlots.size()))
		return slot;

	float before = 0;
	float total = 0;
	for (int32 i = 0; i < static_cast<int32>(fSlots.size()); i++) {
		if (!fSlots[i].valid)
			continue;
		if (i < index)
			before += fExtra[i];
		total += fExtra[i];
	}
	slot.extra = fExtra[index];
	slot.left = fSlots[index].left + before - total / 2;
	slot.width = fSlots[index].width + slot.extra;
	return slot;
}


void
DockMagnifier::_Retarget()
{
	fTarget.assign(fSlots.size(), 0.0f);
	if (fCenter < 0 || fGrowth <= 0)
		return;

	// the places of the tiles that grow, counted among themselves, so that a separator does not
	// count as a step away from the center
	int32 rank = 0;
	int32 centerRank = 0;
	std::vector<int32> ranks(fSlots.size(), -1);
	for (int32 i = 0; i < static_cast<int32>(fSlots.size()); i++) {
		if (!fSlots[i].valid || !fSlots[i].grows)
			continue;
		ranks[i] = rank;
		if (i == fCenter)
			centerRank = rank;
		rank++;
	}
	for (int32 i = 0; i < static_cast<int32>(fSlots.size()); i++) {
		if (ranks[i] < 0)
			continue;
		int32 distance = ranks[i] > centerRank ? ranks[i] - centerRank : centerRank - ranks[i];
		if (distance < kNeighbourCount)
			fTarget[i] = fGrowth * kNeighbourShare[distance];
	}
}
