/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_ENGINE_H
#define PLAYER_ENGINE_H


#include <Locker.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <OS.h>
#include <SoundPlayer.h>
#include <String.h>
#include <SupportDefs.h>


class PlayerEngine {
public:
	PlayerEngine(const BMessenger& target);
	~PlayerEngine();
	status_t Load(const char* path);
	void Unload();
	bool IsLoaded();
	void Play();
	void Pause();
	bool IsPlaying();
	void Seek(bigtime_t time);
	bigtime_t Position();
	bigtime_t Duration();
	void SetVolume(float volume);
	// The loudness (root mean square, 0 to 1) of the last buffer that was played, per channel.
	void Levels(float* left, float* right);
	// The sample rate and the channels of the decoded sound, such as "44.1 kHz  -  Stereo".
	BString FormatText();

private:
	static void _PlayBuffer(void* cookie, void* buffer, size_t size,
		const media_raw_audio_format& format);
	void _Fill(void* buffer, size_t size);
	// The loudness of one buffer for the gauges; a mono song feeds both.
	void _Measure(const float* samples, int64 frames);

	BLocker fLock;
	BMessenger fTarget;
	BMediaFile* fFile;
	BMediaTrack* fTrack;
	BSoundPlayer* fPlayer;
	size_t fFrameSize;
	int32 fChannels;
	float fFrameRate;
	float fLevelLeft;
	float fLevelRight;
	bigtime_t fDuration;
	bool fEnded;
	bool fPlaying;
	float fVolume;
};


#endif	// PLAYER_ENGINE_H
