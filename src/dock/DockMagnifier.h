/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_MAGNIFIER_H
#define DOCK_MAGNIFIER_H


// The fisheye of the dock: the tile under the mouse grows, the two on each side of it grow less,
// and the rest of the row makes room. The bar does not change its width, it has spare room at
// both ends, Slack() wide in all, that the row grows into. Nothing here needs a window, so it can
// be tested.

#include <vector>

#include <SupportDefs.h>


// A tile at rest. A tile that is not in sight is not valid, a separator does not grow.
struct MagnifySlot {
	float left;
	float width;
	bool valid;
	bool grows;
};


// A tile as it is drawn now: where it starts, how wide it is, and how much bigger than at rest.
struct MagnifiedSlot {
	float left;
	float width;
	float extra;
};


class DockMagnifier {
public:
	DockMagnifier();

	// How much wider and taller than at rest the tile under the mouse gets. Zero turns the
	// fisheye off.
	void SetGrowth(float growth);
	float Growth() const;

	// The room the whole wave takes, for a growth of the tile under the mouse.
	static float SlackFor(float growth);

	void SetSlots(const std::vector<MagnifySlot>& slots);

	// The tile under the mouse, or -1 for none. A tile that does not grow can not be the center.
	void SetCenter(int32 index);
	int32 Center() const;

	// Moves every tile toward its size for the center, as much as the seconds allow. Returns
	// whether anything is still moving.
	bool Step(float seconds);
	bool IsResting() const;

	MagnifiedSlot SlotAt(int32 index) const;

private:
	void _Retarget();

	std::vector<MagnifySlot> fSlots;
	std::vector<float> fExtra;
	std::vector<float> fTarget;
	float fGrowth;
	int32 fCenter;
};


#endif	// DOCK_MAGNIFIER_H
