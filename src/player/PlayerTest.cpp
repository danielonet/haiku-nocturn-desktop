/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Checks the library logic of Nocturne Player (time text, sorting, search, albums and artists,
// the loudness gauge) without a window or a sound: `make test`, then ./PlayerTest.


#include "PlayerLibrary.h"

#include "NocturneTest.h"


static Track
MakeTrack(const char* title, const char* artist, const char* album, int32 number)
{
	Track track;
	track.title = title;
	track.artist = artist;
	track.album = album;
	track.number = number;
	track.duration = 0;
	return track;
}


static std::vector<Track>
SampleTracks()
{
	std::vector<Track> tracks;
	tracks.push_back(MakeTrack("Zebra", "Beta", "Second", 2));
	tracks.push_back(MakeTrack("alpha", "Beta", "Second", 1));
	tracks.push_back(MakeTrack("Solo", "alpha band", "First", 0));
	tracks.push_back(MakeTrack("Loose", "", "", 0));
	tracks.push_back(MakeTrack("Other", "Beta", "Third", 5));
	tracks.push_back(MakeTrack("Last", "Beta", "Second", 3));
	return tracks;
}


static void
TestFormatTime()
{
	NOCTURNE_CHECK_STRING(FormatTime(0).String(), "0:00");
	NOCTURNE_CHECK_STRING(FormatTime(9 * 1000000LL).String(), "0:09");
	NOCTURNE_CHECK_STRING(FormatTime(59999999).String(), "0:59");
	NOCTURNE_CHECK_STRING(FormatTime(60 * 1000000LL).String(), "1:00");
	NOCTURNE_CHECK_STRING(FormatTime(187 * 1000000LL).String(), "3:07");
	NOCTURNE_CHECK_STRING(FormatTime(3725 * 1000000LL).String(), "62:05");
}


static void
TestContains()
{
	NOCTURNE_CHECK(Contains("Hello World", "world"));
	NOCTURNE_CHECK(Contains("Hello World", "hello"));
	NOCTURNE_CHECK(Contains("Hello World", "o w"));
	NOCTURNE_CHECK(!Contains("Hello", "xyz"));
	NOCTURNE_CHECK(Contains("anything", ""));
	NOCTURNE_CHECK(!Contains("", "a"));
}


static void
TestAudioExtension()
{
	NOCTURNE_CHECK(HasAudioExtension("song.mp3"));
	NOCTURNE_CHECK(HasAudioExtension("SONG.FLAC"));
	NOCTURNE_CHECK(HasAudioExtension("a.b.opus"));
	NOCTURNE_CHECK(HasAudioExtension("x.m4a"));
	NOCTURNE_CHECK(!HasAudioExtension("cover.jpg"));
	NOCTURNE_CHECK(!HasAudioExtension("song.mp3.txt"));
	NOCTURNE_CHECK(!HasAudioExtension("notes"));
	// shorter than the extension by one character: no dot, so no extension
	NOCTURNE_CHECK(!HasAudioExtension("mp3"));
	NOCTURNE_CHECK(!HasAudioExtension("flac"));
	NOCTURNE_CHECK(!HasAudioExtension(""));
}


static void
TestSort()
{
	std::vector<Track> tracks = SampleTracks();
	SortTracks(tracks);

	// no artist first, then "alpha band", then Beta by album and track number
	NOCTURNE_CHECK_STRING(tracks[0].title.String(), "Loose");
	NOCTURNE_CHECK_STRING(tracks[1].title.String(), "Solo");
	NOCTURNE_CHECK_STRING(tracks[2].title.String(), "alpha");
	NOCTURNE_CHECK_STRING(tracks[3].title.String(), "Zebra");
	NOCTURNE_CHECK_STRING(tracks[4].title.String(), "Last");
	NOCTURNE_CHECK_STRING(tracks[5].title.String(), "Other");

	Track first = MakeTrack("b", "A", "X", 0);
	Track second = MakeTrack("a", "A", "X", 0);
	NOCTURNE_CHECK(TrackBefore(second, first));
	NOCTURNE_CHECK(!TrackBefore(first, second));
	NOCTURNE_CHECK(!TrackBefore(first, first));
}


static void
TestTrackShown()
{
	Track track = MakeTrack("Moon River", "Andy Williams", "Greatest", 1);
	NOCTURNE_CHECK(TrackShown(track, false, kGroupAlbum, "", ""));
	NOCTURNE_CHECK(TrackShown(track, false, kGroupAlbum, "", "moon"));
	NOCTURNE_CHECK(TrackShown(track, false, kGroupAlbum, "", "williams"));
	NOCTURNE_CHECK(TrackShown(track, false, kGroupAlbum, "", "great"));
	NOCTURNE_CHECK(!TrackShown(track, false, kGroupAlbum, "", "sun"));

	NOCTURNE_CHECK(TrackShown(track, true, kGroupAlbum, "Greatest", ""));
	NOCTURNE_CHECK(!TrackShown(track, true, kGroupAlbum, "Other", ""));
	NOCTURNE_CHECK(TrackShown(track, true, kGroupArtist, "Andy Williams", ""));
	NOCTURNE_CHECK(!TrackShown(track, true, kGroupArtist, "Greatest", ""));
	NOCTURNE_CHECK(!TrackShown(track, true, kGroupAlbum, "Greatest", "sun"));
}


static void
TestGroups()
{
	std::vector<Track> tracks = SampleTracks();

	std::vector<Group> albums;
	BuildGroups(tracks, kGroupAlbum, "", albums);
	NOCTURNE_CHECK(albums.size() == 3);
	NOCTURNE_CHECK_STRING(albums[0].name.String(), "First");
	NOCTURNE_CHECK(albums[0].count == 1);
	NOCTURNE_CHECK_STRING(albums[0].artist.String(), "alpha band");
	NOCTURNE_CHECK_STRING(albums[1].name.String(), "Second");
	NOCTURNE_CHECK(albums[1].count == 3);
	NOCTURNE_CHECK_STRING(albums[2].name.String(), "Third");

	std::vector<Group> artists;
	BuildGroups(tracks, kGroupArtist, "", artists);
	NOCTURNE_CHECK(artists.size() == 2);
	NOCTURNE_CHECK_STRING(artists[0].name.String(), "alpha band");
	NOCTURNE_CHECK_STRING(artists[1].name.String(), "Beta");
	NOCTURNE_CHECK(artists[1].count == 4);

	// the search matches the name and the artist
	std::vector<Group> found;
	BuildGroups(tracks, kGroupAlbum, "sec", found);
	NOCTURNE_CHECK(found.size() == 1);
	found.clear();
	BuildGroups(tracks, kGroupAlbum, "alpha", found);
	NOCTURNE_CHECK(found.size() == 1);
	NOCTURNE_CHECK_STRING(found[0].name.String(), "First");
	found.clear();
	BuildGroups(tracks, kGroupAlbum, "nothing", found);
	NOCTURNE_CHECK(found.empty());

	std::vector<Group> none;
	BuildGroups(std::vector<Track>(), kGroupArtist, "", none);
	NOCTURNE_CHECK(none.empty());
}


static void
TestGroupDetail()
{
	Group group;
	group.name = "Second";
	group.artist = "Beta";
	group.count = 3;
	NOCTURNE_CHECK_STRING(GroupDetail(kGroupAlbum, group).String(), "Beta  -  3 songs");
	NOCTURNE_CHECK_STRING(GroupDetail(kGroupArtist, group).String(), "3 songs");
	group.count = 1;
	NOCTURNE_CHECK_STRING(GroupDetail(kGroupAlbum, group).String(), "Beta  -  1 song");
	group.artist = "";
	NOCTURNE_CHECK_STRING(GroupDetail(kGroupAlbum, group).String(), "1 song");
}


static void
TestMeterTarget()
{
	NOCTURNE_CHECK(MeterTarget(0) == 0);
	NOCTURNE_CHECK(MeterTarget(0.00001f) == 0);
	NOCTURNE_CHECK(MeterTarget(0.00004f) >= 0);
	// -14 dB is 0 VU, which is 20 of the 23 steps of the scale
	float zeroVu = MeterTarget(0.19952623f);
	NOCTURNE_CHECK(zeroVu > 0.86f && zeroVu < 0.88f);
	NOCTURNE_CHECK(MeterTarget(1.0f) > zeroVu);
	NOCTURNE_CHECK(MeterTarget(100.0f) == 1.05f);
}


int
main()
{
	TestFormatTime();
	TestContains();
	TestAudioExtension();
	TestSort();
	TestTrackShown();
	TestGroups();
	TestGroupDetail();
	TestMeterTarget();
	return NocturneTestResult();
}
