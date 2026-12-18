/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef NOCTURNE_COVERS_H
#define NOCTURNE_COVERS_H


// Finds the cover picture of a song for the Nocturne Player. A cover that was found is kept
// in ~/config/settings/Nocturne/covers, so a song is looked up on the net only once.

#include <String.h>

namespace Nocturne {

// Looks for the cover of a song by its tags: first in the cache, then for a picture called
// cover, folder, front or album in the song's folder, and, when online is true, at the music
// services iTunes, Deezer and MusicBrainz (with the Cover Art Archive), one after the other,
// until one knows the song. The service gets the artist, album and title text and nothing else.
// On B_OK path is the picture's file. It blocks while it waits for the net, so call it from a
// thread of its own.
status_t FindCover(const char* artist, const char* album, const char* title, const char* folder,
	bool online, BString& path);

}	// namespace Nocturne


#endif	// NOCTURNE_COVERS_H
