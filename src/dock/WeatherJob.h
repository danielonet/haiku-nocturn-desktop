/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WEATHER_JOB_H
#define WEATHER_JOB_H


#include <Messenger.h>
#include <SupportDefs.h>

#include "NocturneWeather.h"


// Runs UpdateWeather() away from the window thread, because it waits for the network.
struct WeatherJob {
	BMessenger target;
	bool force;
};


// Runs the update check away from the window thread, because pkgman waits for the network.
int32 UpdateCheckThread(void* data);

int32 WeatherThread(void* data);


#endif	// WEATHER_JOB_H
