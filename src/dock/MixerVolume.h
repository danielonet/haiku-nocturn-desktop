/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef MIXER_VOLUME_H
#define MIXER_VOLUME_H


#include <ParameterWeb.h>
#include <SupportDefs.h>


class MixerVolume {
public:
	MixerVolume();
	~MixerVolume();
	bool Connect();
	// 0 to 100
	int32 Level();
	void SetLevel(int32 level);
	bool IsMuted();
	void SetMuted(bool muted);

private:
	BParameterWeb* fWeb;
	BContinuousParameter* fGain;
	BDiscreteParameter* fMute;
};


#endif	// MIXER_VOLUME_H
