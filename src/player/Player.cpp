/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// Nocturne Player: a music player built around the album cover (idea 2 of the player concepts,
// design/screens/player-options.html). On the left the cover of the song that plays, found by
// the song's tags in its folder or at a music service, its title, artist and format, and two
// needle gauges that move with the sound. On the right the tabs Songs, Albums and Artists, a
// search box and the list. Below are the seek bar, the transport buttons and the volume. The
// library is a walk over the music folder's attributes; playback goes through the Media Kit
// (PlayerEngine), which also measures the loudness for the gauges.


#include "NocturneLog.h"
#include "PlayerApp.h"


int
main()
{
	Nocturne::Log::Start("NocturnePlayer");
	try {
		PlayerApp app;
		app.Run();
	} catch (...) {
		Nocturne::Log::Exception("main");
		return 1;
	}
	Nocturne::Log::Stop();
	return 0;
}

