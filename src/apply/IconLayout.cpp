/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "IconLayout.h"


namespace Nocturne {


std::vector<BPoint>
IconPositions(BRect screen, BRect dock, int32 count)
{
	std::vector<BPoint> positions;
	if (dock.IsValid())
		dock.InsetBy(-kIconMargin, -kIconMargin);

	float x = kIconMargin;
	float y = kIconTopBarBottom + kIconMargin;
	for (int32 i = 0; i < count; i++) {
		// next free slot: down the column, then to the next column, never under the dock
		for (;;) {
			if (y + kIconRowHeight > screen.bottom - kIconMargin) {
				y = kIconTopBarBottom + kIconMargin;
				x += kIconColumnWidth;
			}
			BRect slot(x, y, x + kIconColumnWidth - 1, y + kIconRowHeight - 1);
			if (!dock.IsValid() || !dock.Intersects(slot))
				break;
			y += kIconRowHeight;
		}
		if (x + kIconColumnWidth > screen.right)
			break;

		// the icon is centered in the column
		positions.push_back(BPoint(x + (kIconColumnWidth - kIconWidth) / 2, y));
		y += kIconRowHeight;
	}
	return positions;
}


BPoint
CornerPosition(BRect screen)
{
	return BPoint(kIconMargin + (kIconColumnWidth - kIconWidth) / 2,
		screen.bottom - kIconMargin - kIconRowHeight);
}


}	// namespace Nocturne
