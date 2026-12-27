/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "BatteryLevel.h"

#include <algorithm>


int32
BatteryFullCharge(int32 lastFullCharge, int32 designCapacity)
{
	int32 fullCharge = lastFullCharge > 0 ? lastFullCharge : designCapacity;
	return fullCharge > 0 ? fullCharge : 0;
}


bool
BatteryPercent(int32 capacity, int32 fullCharge, int32& percent)
{
	if (fullCharge <= 0 || capacity < 0 || capacity > fullCharge)
		return false;
	// 64 bits: a charge in mWh times 100 is more than 32 bits for a large battery
	percent = std::min<int32>(100, static_cast<int32>(static_cast<int64>(capacity) * 100
		/ fullCharge));
	return true;
}


bool
BatterySwapped(int32 lastCapacity, int32 capacity)
{
	return lastCapacity >= 0 && (lastCapacity == 0) != (capacity == 0);
}
