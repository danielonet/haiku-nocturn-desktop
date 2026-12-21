/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PLAYER_LIBRARY_H
#define PLAYER_LIBRARY_H


#include <OS.h>
#include <String.h>

#include <vector>


struct Track {
	BString path;
	BString title;
	BString artist;
	BString album;
	int32 number;
	bigtime_t duration;
};


// A group of songs in the Albums and Artists tabs: the name, and how many songs it holds.
enum GroupKind {
	kGroupAlbum,
	kGroupArtist
};


struct Group {
	BString name;
	BString artist;
	int32 count;
};


// "3:07" for a time in microseconds
BString FormatTime(bigtime_t time);

// Whether "text" holds "lowerNeedle", which must be lower case, ignoring case.
bool Contains(const BString& text, const BString& lowerNeedle);

// Whether the file name ends in the extension of an audio format.
bool HasAudioExtension(const char* name);

// The order of the song list: artist, album, track number, title.
bool TrackBefore(const Track& first, const Track& second);
void SortTracks(std::vector<Track>& tracks);

// Whether the song shows with the album or artist filter and the lower case search text.
bool TrackShown(const Track& track, bool hasFilter, GroupKind filterKind,
	const BString& filterName, const BString& lowerNeedle);

// The albums or the artists that match the search, with how many songs each holds.
void BuildGroups(const std::vector<Track>& tracks, GroupKind kind, const BString& lowerNeedle,
	std::vector<Group>& groups);

// The second line of a group in the list, for example "Artist  -  3 songs".
BString GroupDetail(GroupKind kind, const Group& group);

// Where the needle of a loudness gauge goes for a linear level: 0 for silence, 1 at the
// highest mark.
float MeterTarget(float level);


#endif	// PLAYER_LIBRARY_H
