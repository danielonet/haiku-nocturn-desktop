/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "MixerVolume.h"

#include <algorithm>
#include <string.h>

#include <MediaRoster.h>
#include <OS.h>
#include <Roster.h>
#include <SupportDefs.h>


MixerVolume::MixerVolume()
	:
	fWeb(NULL),
	fGain(NULL),
	fMute(NULL)
{
}


MixerVolume::~MixerVolume()
{
	delete fWeb;
}


bool
MixerVolume::Connect()
{
	if (fGain != NULL)
		return true;
	if (!be_roster->IsRunning("application/x-vnd.Be.media-server"))
		return false;
	BMediaRoster* roster = BMediaRoster::Roster();
	media_node mixer;
	if (roster == NULL || roster->GetAudioMixer(&mixer) != B_OK)
		return false;
	if (roster->GetParameterWebFor(mixer, &fWeb) != B_OK)
		return false;
	for (int32 i = 0; i < fWeb->CountParameters(); i++) {
		BParameter* parameter = fWeb->ParameterAt(i);
		if (parameter->Type() == BParameter::B_CONTINUOUS_PARAMETER
			&& strcmp(parameter->Kind(), B_MASTER_GAIN) == 0)
			fGain = static_cast<BContinuousParameter*>(parameter);
		else if (parameter->Type() == BParameter::B_DISCRETE_PARAMETER
			&& strcmp(parameter->Kind(), B_MUTE) == 0)
			fMute = static_cast<BDiscreteParameter*>(parameter);
	}
	return fGain != NULL;
}


int32
MixerVolume::Level()
{
	if (!Connect())
		return 0;
	float values[8];
	size_t size = sizeof(values);
	bigtime_t when;
	if (fGain->GetValue(values, &size, &when) != B_OK || size < sizeof(float))
		return 0;
	float range = fGain->MaxValue() - fGain->MinValue();
	if (range <= 0)
		return 0;
	return static_cast<int32>((values[0] - fGain->MinValue()) * 100 / range + 0.5f);
}


void
MixerVolume::SetLevel(int32 level)
{
	if (!Connect())
		return;
	float value = fGain->MinValue() + (fGain->MaxValue() - fGain->MinValue()) * level / 100;
	float values[8];
	int32 channels = std::min<int32>(fGain->CountChannels(), 8);
	for (int32 i = 0; i < channels; i++)
		values[i] = value;
	fGain->SetValue(values, channels * sizeof(float), system_time());
}


bool
MixerVolume::IsMuted()
{
	if (!Connect() || fMute == NULL)
		return false;
	int32 value = 0;
	size_t size = sizeof(value);
	bigtime_t when;
	return fMute->GetValue(&value, &size, &when) == B_OK && value != 0;
}


void
MixerVolume::SetMuted(bool muted)
{
	if (!Connect() || fMute == NULL)
		return;
	int32 value = muted ? 1 : 0;
	fMute->SetValue(&value, sizeof(value), system_time());
}
