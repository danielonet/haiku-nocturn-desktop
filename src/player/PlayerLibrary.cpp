/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "PlayerLibrary.h"

#include <math.h>
#include <string.h>

#include <algorithm>

#include "PlayerDefs.h"


BString
FormatTime(bigtime_t time)
{
	int32 seconds = static_cast<int32>(time / 1000000);
	BString text;
	text << seconds / 60 << ":";
	if (seconds % 60 < 10)
		text << "0";
	text << seconds % 60;
	return text;
}


bool
Contains(const BString& text, const BString& lowerNeedle)
{
	BString lower(text);
	lower.ToLower();
	return lower.FindFirst(lowerNeedle) >= 0;
}


bool
HasAudioExtension(const char* name)
{
	BString file(name);
	file.ToLower();
	static const char* const kExtensions[] = {".mp3", ".ogg", ".oga", ".opus", ".flac", ".wav",
		".m4a", ".aac", ".wma"};
	for (size_t i = 0; i < sizeof(kExtensions) / sizeof(kExtensions[0]); i++) {
		int32 length = static_cast<int32>(strlen(kExtensions[i]));
		if (file.Length() >= length && file.FindLast(kExtensions[i]) == file.Length() - length)
			return true;
	}
	return false;
}


bool
TrackBefore(const Track& first, const Track& second)
{
	int result = first.artist.ICompare(second.artist);
	if (result == 0)
		result = first.album.ICompare(second.album);
	if (result == 0 && first.number != second.number)
		return first.number < second.number;
	if (result == 0)
		result = first.title.ICompare(second.title);
	return result < 0;
}


void
SortTracks(std::vector<Track>& tracks)
{
	std::sort(tracks.begin(), tracks.end(), TrackBefore);
}


bool
TrackShown(const Track& track, bool hasFilter, GroupKind filterKind, const BString& filterName,
	const BString& lowerNeedle)
{
	if (hasFilter && filterKind == kGroupAlbum && track.album != filterName)
		return false;
	if (hasFilter && filterKind == kGroupArtist && track.artist != filterName)
		return false;
	if (lowerNeedle.Length() > 0 && !Contains(track.title, lowerNeedle)
		&& !Contains(track.artist, lowerNeedle) && !Contains(track.album, lowerNeedle))
		return false;
	return true;
}


static bool
GroupBefore(const Group& first, const Group& second)
{
	return first.name.ICompare(second.name) < 0;
}


void
BuildGroups(const std::vector<Track>& tracks, GroupKind kind, const BString& lowerNeedle,
	std::vector<Group>& groups)
{
	for (size_t i = 0; i < tracks.size(); i++) {
		const Track& track = tracks[i];
		const BString& name = kind == kGroupAlbum ? track.album : track.artist;
		if (name.Length() == 0)
			continue;
		size_t at = 0;
		while (at < groups.size() && groups[at].name != name)
			at++;
		if (at == groups.size()) {
			Group group;
			group.name = name;
			group.artist = track.artist;
			group.count = 0;
			groups.push_back(group);
		}
		groups[at].count++;
	}
	std::sort(groups.begin(), groups.end(), GroupBefore);
	for (size_t i = groups.size(); i > 0; i--) {
		const Group& group = groups[i - 1];
		if (lowerNeedle.Length() > 0 && !Contains(group.name, lowerNeedle)
			&& !Contains(group.artist, lowerNeedle))
			groups.erase(groups.begin() + (i - 1));
	}
}


BString
GroupDetail(GroupKind kind, const Group& group)
{
	BString detail;
	if (kind == kGroupAlbum && group.artist.Length() > 0)
		detail << group.artist << "  -  ";
	detail << group.count << (group.count == 1 ? " song" : " songs");
	return detail;
}


float
MeterTarget(float level)
{
	float target = 0;
	if (level > 0.00003f) {
		float vu = 20 * log10f(level) + kMeterReferenceDecibel;
		target = (vu - kMeterLowest) / (kMeterHighest - kMeterLowest);
	}
	return std::max(0.0f, std::min(1.05f, target));
}
