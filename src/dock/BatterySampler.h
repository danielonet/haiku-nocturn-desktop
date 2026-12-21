/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef BATTERY_SAMPLER_H
#define BATTERY_SAMPLER_H


#include <Locker.h>
#include <OS.h>
#include <SupportDefs.h>


// What the battery glyph in the top bar shows.
struct BatteryStatus {
	BatteryStatus()
		:
		present(false),
		percent(0),
		charging(false)
	{
	}

	bool present;
	// false on machines without a battery: the glyph is left out
	int32 percent;
	bool charging;
};


class BatterySampler {
public:
								BatterySampler();
								~BatterySampler();

			BatteryStatus		Status();

private:
	static	int32				_Run(void* self);
			void				_Loop();
			bool				_Open();
			bool				_Read(BatteryStatus& status, bigtime_t& duration);
			bool				_ReadFullCharge();

private:
			BLocker				fLock;
			BatteryStatus		fStatus;
			sem_id				fQuit;
			thread_id			fThread;
			int					fDevice;
			int32				fFullCharge;
			int32				fLastCapacity;
			int32				fSamples;
			bool				fReportedMissing;
};


#endif	// BATTERY_SAMPLER_H
