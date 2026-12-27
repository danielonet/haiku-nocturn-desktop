/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "BatteryLevel.h"

#include <limits.h>

#include "NocturneTest.h"


static void
TestFullCharge()
{
	NOCTURNE_CHECK(BatteryFullCharge(4000, 5000) == 4000);
	// the firmware does not know the last full charge: the design capacity
	NOCTURNE_CHECK(BatteryFullCharge(0, 5000) == 5000);
	NOCTURNE_CHECK(BatteryFullCharge(-1, 5000) == 5000);
	// neither is known
	NOCTURNE_CHECK(BatteryFullCharge(0, 0) == 0);
	NOCTURNE_CHECK(BatteryFullCharge(0, -3) == 0);
}


static void
TestPercent()
{
	int32 percent = -1;
	NOCTURNE_CHECK(BatteryPercent(0, 4000, percent) && percent == 0);
	NOCTURNE_CHECK(BatteryPercent(2000, 4000, percent) && percent == 50);
	NOCTURNE_CHECK(BatteryPercent(3999, 4000, percent) && percent == 99);
	NOCTURNE_CHECK(BatteryPercent(4000, 4000, percent) && percent == 100);
	NOCTURNE_CHECK(BatteryPercent(1, 3, percent) && percent == 33);

	// a large battery: the charge times 100 does not fit in 32 bits
	NOCTURNE_CHECK(BatteryPercent(INT_MAX / 2, INT_MAX, percent) && percent == 49);

	// bad readings
	percent = 77;
	NOCTURNE_CHECK(!BatteryPercent(4001, 4000, percent));
	NOCTURNE_CHECK(!BatteryPercent(-1, 4000, percent));
	NOCTURNE_CHECK(!BatteryPercent(10, 0, percent));
	NOCTURNE_CHECK(!BatteryPercent(0, 0, percent));
	NOCTURNE_CHECK(!BatteryPercent(10, -5, percent));
	NOCTURNE_CHECK(percent == 77);
}


static void
TestSwapped()
{
	// the first reading has no earlier one
	NOCTURNE_CHECK(!BatterySwapped(-1, 0));
	NOCTURNE_CHECK(!BatterySwapped(-1, 3000));
	// a battery put in, taken out
	NOCTURNE_CHECK(BatterySwapped(0, 3000));
	NOCTURNE_CHECK(BatterySwapped(3000, 0));
	// the same battery, charging or not
	NOCTURNE_CHECK(!BatterySwapped(3000, 3100));
	NOCTURNE_CHECK(!BatterySwapped(0, 0));
}


int
main()
{
	TestFullCharge();
	TestPercent();
	TestSwapped();
	return NocturneTestResult();
}
