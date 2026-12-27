/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef BATTERY_LEVEL_H
#define BATTERY_LEVEL_H


// The arithmetic of the battery reading (BatterySampler.cpp), apart from the device: what the
// battery holds when it is full, the percent of a charge, and when a battery was swapped.

#include <SupportDefs.h>


// What the battery holds when it is full: the last full charge the firmware knows, or what the
// battery was designed for when it does not know it. 0 when neither is known.
int32 BatteryFullCharge(int32 lastFullCharge, int32 designCapacity);

// The charge as a percent of a full battery, 0 to 100. False when the reading cannot be right:
// a charge under 0, a charge that is more than the battery holds, a battery of no size.
bool BatteryPercent(int32 capacity, int32 fullCharge, int32& percent);

// A battery was put in or taken out when the charge went from 0 to something or the other way.
// Its size may have changed, so the full charge is read again.
bool BatterySwapped(int32 lastCapacity, int32 capacity);


#endif	// BATTERY_LEVEL_H
