/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "BatterySampler.h"

#include <algorithm>
#include <string.h>

#include <AutoLocker.h>
#include <Directory.h>
#include <Locker.h>
#include <OS.h>
#include <Path.h>
#include <SupportDefs.h>
#include <device/power_managment.h>

#include "DockDefs.h"
#include "NocturneLog.h"


using namespace Nocturne;


BatterySampler::BatterySampler()
	:
	fLock("battery"),
	fQuit(create_sem(0, "battery quit")),
	fThread(-1),
	fDevice(-1),
	fFullCharge(0),
	fLastCapacity(-1),
	fSamples(0),
	fReportedMissing(false)
{
	fThread = spawn_thread(_Run, "battery sampler", B_LOW_PRIORITY, this);
	if (fThread >= 0)
		resume_thread(fThread);
	else
		Nocturne::Log::Error("battery: cannot start the sampler: %s", strerror(fThread));
}


BatterySampler::~BatterySampler()
{
	// the thread is waiting on the semaphore, or reading: deleting it wakes it for good
	delete_sem(fQuit);
	if (fThread >= 0) {
		status_t result;
		wait_for_thread(fThread, &result);
	}
	if (fDevice >= 0)
		close(fDevice);
}


BatteryStatus
BatterySampler::Status()
{
	AutoLocker<BLocker> locker(fLock);
	return fStatus;
}


int32
BatterySampler::_Run(void* self)
{
	static_cast<BatterySampler*>(self)->_Loop();
	return 0;
}


void
BatterySampler::_Loop()
{
	for (;;) {
		BatteryStatus status;
		bigtime_t duration = 0;
		bool present = _Read(status, duration);
		if (present && fSamples++ == 0) {
			Nocturne::Log::Info("battery: %d%%, a reading takes %d ms", static_cast<int>(
				status.percent), static_cast<int>(duration / 1000));
		}
		if (!present && !fReportedMissing) {
			// without this line a missing icon leaves no trace in the log
			Nocturne::Log::Info("battery: none could be read, the top bar shows no battery");
			fReportedMissing = true;
		}

		if (duration > kBatterySlowReading) {
			Nocturne::Log::Error("battery: a reading took %d ms, longer than %d ms: the battery "
				"is left off the top bar", static_cast<int>(duration / 1000),
				static_cast<int>(kBatterySlowReading / 1000));
			return;
		}

		{
			AutoLocker<BLocker> locker(fLock);
			fStatus = status;
		}
		// the semaphore is deleted when the top bar closes: that ends the wait early
		if (acquire_sem_etc(fQuit, 1, B_RELATIVE_TIMEOUT, kBatterySampleInterval) != B_TIMED_OUT)
			return;
	}
}


// Opens the first battery device that holds a battery. A machine may list a slot that is empty
// before the one in use.
bool
BatterySampler::_Open()
{
	if (fDevice >= 0)
		return true;

	BDirectory directory("/dev/power/acpi_battery");
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BPath path(&ref);
		fDevice = open(path.Path(), O_RDWR);
		if (fDevice < 0)
			continue;
		fFullCharge = 0;
		fLastCapacity = -1;
		if (_ReadFullCharge())
			return true;
		close(fDevice);
		fDevice = -1;
	}
	return false;
}


// The capacity of the battery when it is full, or what it was designed for when the firmware does
// not know it.
bool
BatterySampler::_ReadFullCharge()
{
	acpi_extended_battery_info extended;
	if (ioctl(fDevice, GET_EXTENDED_BATTERY_INFO, &extended, sizeof(extended)) != B_OK)
		return false;

	fFullCharge = extended.last_full_charge > 0 ? extended.last_full_charge
		: extended.design_capacity;
	return fFullCharge > 0;
}


// False when there is no battery or it cannot be read. "duration" is the time the firmware took
// for the charge: the capacity is read only once and may be slow without harm.
bool
BatterySampler::_Read(BatteryStatus& status, bigtime_t& duration)
{
	if (!_Open())
		return false;

	acpi_battery_info info;
	bigtime_t start = system_time();
	bool read = ioctl(fDevice, GET_BATTERY_INFO, &info, sizeof(info)) == B_OK;
	duration += system_time() - start;
	if (!read) {
		// the device may be gone: open it again next time
		close(fDevice);
		fDevice = -1;
		return false;
	}
	// a charge that is more than the battery holds is a bad reading
	if (info.capacity < 0 || info.capacity > fFullCharge)
		return false;

	if (fLastCapacity >= 0 && (fLastCapacity == 0) != (info.capacity == 0)) {
		// a battery was put in or taken out: its size may have changed
		if (!_ReadFullCharge() || info.capacity > fFullCharge)
			return false;
	}
	fLastCapacity = info.capacity;

	status.present = true;
	status.percent = std::min(100, static_cast<int32>(info.capacity * 100 / fFullCharge));
	status.charging = (info.state & BATTERY_CHARGING) != 0;
	return true;
}
