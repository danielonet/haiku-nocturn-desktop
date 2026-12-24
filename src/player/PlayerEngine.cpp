/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlayerEngine.h"

#include <algorithm>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include <AutoLocker.h>
#include <Locker.h>
#include <MediaFile.h>
#include <MediaTrack.h>
#include <Message.h>
#include <OS.h>
#include <SoundPlayer.h>
#include <String.h>
#include <SupportDefs.h>

#include "PlayerDefs.h"


PlayerEngine::PlayerEngine(const BMessenger& target)
	:
	fLock("player engine"),
	fTarget(target),
	fFile(NULL),
	fTrack(NULL),
	fPlayer(NULL),
	fFrameSize(8),
	fChannels(2),
	fFrameRate(44100),
	fLevelLeft(0),
	fLevelRight(0),
	fDuration(0),
	fEnded(false),
	fPlaying(false),
	fVolume(0.7f)
{
}


PlayerEngine::~PlayerEngine()
{
	Unload();
}


status_t
PlayerEngine::Load(const char* path)
{
	Unload();

	entry_ref ref;
	status_t status = get_ref_for_path(path, &ref);
	if (status != B_OK)
		return status;
	BMediaFile* file = new BMediaFile(&ref);
	status = file->InitCheck();
	BMediaTrack* track = NULL;
	media_format format;
	if (status == B_OK) {
		status = B_ERROR;
		for (int32 i = 0; i < file->CountTracks(); i++) {
			BMediaTrack* candidate = file->TrackAt(i);
			if (candidate == NULL)
				continue;
			memset(&format, 0, sizeof(format));
			format.type = B_MEDIA_RAW_AUDIO;
			format.u.raw_audio = media_raw_audio_format::wildcard;
			format.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
			format.u.raw_audio.byte_order = B_MEDIA_HOST_ENDIAN;
			if (candidate->DecodedFormat(&format) == B_OK
				&& format.type == B_MEDIA_RAW_AUDIO) {
				track = candidate;
				status = B_OK;
				break;
			}
			file->ReleaseTrack(candidate);
		}
	}
	if (status != B_OK) {
		delete file;
		return status;
	}

	BSoundPlayer* player = new BSoundPlayer(&format.u.raw_audio, "Nocturne Player",
		_PlayBuffer, NULL, this);
	if (player->InitCheck() != B_OK) {
		delete player;
		file->ReleaseTrack(track);
		delete file;
		// the sound decodes, but nothing can play it: no sound card, or its driver did not start
		return B_DEVICE_NOT_FOUND;
	}
	player->SetVolume(fVolume);

	AutoLocker<BLocker> locker(fLock);
	fFile = file;
	fTrack = track;
	fChannels = std::max<int32>(1, format.u.raw_audio.channel_count);
	fFrameRate = format.u.raw_audio.frame_rate;
	fFrameSize = fChannels * sizeof(float);
	fLevelLeft = 0;
	fLevelRight = 0;
	fDuration = track->Duration();
	fEnded = false;
	fPlayer = player;
	fPlaying = false;
	return B_OK;
}


void
PlayerEngine::Unload()
{
	BSoundPlayer* player;
	BMediaFile* file;
	BMediaTrack* track;
	{
		AutoLocker<BLocker> locker(fLock);
		player = fPlayer;
		file = fFile;
		track = fTrack;
		fPlayer = NULL;
		fFile = NULL;
		fTrack = NULL;
		fPlaying = false;
		fDuration = 0;
	}
	// the sound player thread may wait for the lock, so this runs without it
	if (player != NULL) {
		player->Stop();
		delete player;
	}
	if (file != NULL) {
		if (track != NULL)
			file->ReleaseTrack(track);
		delete file;
	}
}


bool
PlayerEngine::IsLoaded()
{
	AutoLocker<BLocker> locker(fLock);
	return fTrack != NULL;
}


void
PlayerEngine::Play()
{
	AutoLocker<BLocker> locker(fLock);
	if (fPlayer == NULL)
		return;
	fPlayer->Start();
	fPlayer->SetHasData(true);
	fPlaying = true;
}


void
PlayerEngine::Pause()
{
	AutoLocker<BLocker> locker(fLock);
	if (fPlayer == NULL)
		return;
	fPlayer->Stop();
	fPlaying = false;
	fLevelLeft = 0;
	fLevelRight = 0;
}


bool
PlayerEngine::IsPlaying()
{
	AutoLocker<BLocker> locker(fLock);
	return fPlaying;
}


void
PlayerEngine::Seek(bigtime_t time)
{
	AutoLocker<BLocker> locker(fLock);
	if (fTrack == NULL)
		return;
	time = std::max<bigtime_t>(0, std::min(time, fDuration));
	fTrack->SeekToTime(&time);
	fEnded = false;
}


bigtime_t
PlayerEngine::Position()
{
	AutoLocker<BLocker> locker(fLock);
	return fTrack != NULL ? fTrack->CurrentTime() : 0;
}


bigtime_t
PlayerEngine::Duration()
{
	AutoLocker<BLocker> locker(fLock);
	return fDuration;
}


void
PlayerEngine::SetVolume(float volume)
{
	AutoLocker<BLocker> locker(fLock);
	fVolume = volume;
	if (fPlayer != NULL)
		fPlayer->SetVolume(volume);
}


void
PlayerEngine::Levels(float* left, float* right)
{
	AutoLocker<BLocker> locker(fLock);
	*left = fLevelLeft;
	*right = fLevelRight;
}


BString
PlayerEngine::FormatText()
{
	AutoLocker<BLocker> locker(fLock);
	char rate[32];
	float kilohertz = fFrameRate / 1000;
	if (fabsf(kilohertz - roundf(kilohertz)) < 0.05f)
		snprintf(rate, sizeof(rate), "%.0f kHz", kilohertz);
	else
		snprintf(rate, sizeof(rate), "%.1f kHz", kilohertz);
	BString text(rate);
	text << "  -  ";
	if (fChannels == 1)
		text << "Mono";
	else if (fChannels == 2)
		text << "Stereo";
	else
		text << fChannels << " channels";
	return text;
}


void
PlayerEngine::_PlayBuffer(void* cookie, void* buffer, size_t size,
	const media_raw_audio_format& format)
{
	static_cast<PlayerEngine*>(cookie)->_Fill(buffer, size);
}


void
PlayerEngine::_Fill(void* buffer, size_t size)
{
	AutoLocker<BLocker> locker(fLock);
	memset(buffer, 0, size);
	if (fTrack == NULL || !fPlaying) {
		fLevelLeft = 0;
		fLevelRight = 0;
		return;
	}

	int64 frames = 0;
	media_header header;
	status_t status = fTrack->ReadFrames(buffer, &frames, &header);
	if (status == B_OK && frames > 0)
		_Measure(static_cast<const float*>(buffer), frames);
	else {
		fLevelLeft = 0;
		fLevelRight = 0;
	}
	if ((status != B_OK || frames <= 0) && !fEnded) {
		// the rest of the buffer stays silent
		fEnded = true;
		BMessage message(kMsgTrackEnded);
		fTarget.SendMessage(&message);
	}
}


void
PlayerEngine::_Measure(const float* samples, int64 frames)
{
	double left = 0;
	double right = 0;
	for (int64 i = 0; i < frames; i++) {
		float first = samples[i * fChannels];
		float second = fChannels > 1 ? samples[i * fChannels + 1] : first;
		left += first * first;
		right += second * second;
	}
	fLevelLeft = static_cast<float>(sqrt(left / frames));
	fLevelRight = static_cast<float>(sqrt(right / frames));
}
