/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_AUDIO_H
#define PLAYER_AUDIO_H


// The arithmetic of the sound that PlayerEngine plays, apart from the sound card: the loudness
// of a buffer and the text that says what the track is.

#include <String.h>
#include <SupportDefs.h>


// The loudness of a buffer of float samples as the root mean square of each channel, 0 to 1 for
// a sound that does not clip. A mono sound has the same level on both sides. A buffer with no
// frames or no channels is silent.
void MeasureLevels(const float* samples, int64 frames, int32 channels, float& left,
	float& right);

// "44.1 kHz  -  Stereo": the frame rate (a whole number of kHz has no decimal) and the channels.
BString FormatAudioText(float frameRate, int32 channels);


#endif	// PLAYER_AUDIO_H
