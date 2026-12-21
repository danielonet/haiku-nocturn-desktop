/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneCovers.h"

#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>

#include "NocturneSettings.h"


namespace Nocturne {


static const int32 kMaxCandidates = 3;


// ----------------------------------------------------------------------------- helpers

static BString
UrlEncode(const char* text)
{
	BString encoded;
	for (const char* c = text; *c != '\0'; c++) {
		unsigned char byte = static_cast<unsigned char>(*c);
		bool plain = (byte >= 'a' && byte <= 'z') || (byte >= 'A' && byte <= 'Z')
			|| (byte >= '0' && byte <= '9') || byte == '-' || byte == '.' || byte == '_';
		if (plain)
			encoded << static_cast<char>(byte);
		else {
			char buffer[8];
			snprintf(buffer, sizeof(buffer), "%%%02X", byte);
			encoded << buffer;
		}
	}
	return encoded;
}


// The services answer with addresses that go into a shell command line. Only the characters
// of an ordinary address pass, so an answer cannot add a command.
static bool
IsSafeUrl(const BString& url)
{
	if (!url.StartsWith("https://") && !url.StartsWith("http://"))
		return false;
	for (int32 i = 0; i < url.Length(); i++) {
		unsigned char c = static_cast<unsigned char>(url[i]);
		if (!isalnum(c) && strchr(":/._~%?&=-+", c) == NULL)
			return false;
	}
	return true;
}


static BString
Lower(const BString& text)
{
	BString lower(text);
	lower.ToLower();
	return lower;
}


// A title that is a file name loses its extension, so the service gets the words only.
static BString
CleanTitle(const char* title)
{
	BString clean(title);
	int32 dot = clean.FindLast('.');
	if (dot > 0 && clean.Length() - dot <= 5)
		clean.Truncate(dot);
	return clean;
}


static status_t
FetchText(const BString& url, BString& body)
{
	if (!IsSafeUrl(url))
		return B_BAD_VALUE;
	BString command("curl -s -f -L -m 12 -A 'Nocturne-Desktop' '");
	command << url << "'";
	FILE* pipe = popen(command.String(), "r");
	if (pipe == NULL)
		return B_ERROR;
	char buffer[4096];
	for (;;) {
		size_t count = fread(buffer, 1, sizeof(buffer), pipe);
		if (count == 0)
			break;
		body.Append(buffer, count);
	}
	int result = pclose(pipe);
	return result == 0 && body.Length() > 0 ? B_OK : B_ERROR;
}


static status_t
FetchFile(const BString& url, const BString& file)
{
	if (!IsSafeUrl(url) || file.FindFirst('\'') >= 0)
		return B_BAD_VALUE;
	BString command("curl -s -f -L -m 20 -A 'Nocturne-Desktop' -o '");
	command << file << "' '" << url << "'";
	return system(command.String()) == 0 ? B_OK : B_ERROR;
}


// The text value of "key" in the JSON text, looked for from the given position on. The answers
// of the services are flat enough to read by key.
static bool
JsonString(const BString& json, const char* key, int32 from, BString& value)
{
	BString needle;
	needle << "\"" << key << "\"";
	int32 at = json.FindFirst(needle, from);
	if (at < 0)
		return false;
	at += needle.Length();
	while (at < json.Length() && (json[at] == ' ' || json[at] == ':'))
		at++;
	if (at >= json.Length() || json[at] != '"')
		return false;
	at++;
	value = "";
	while (at < json.Length() && json[at] != '"') {
		// Deezer escapes every slash of an address
		if (json[at] == '\\' && at + 1 < json.Length())
			at++;
		value << json[at];
		at++;
	}
	return value.Length() > 0;
}


// Services give several songs for a search. This takes the picture of the first song whose
// artist matches (or of the first one when the artist is not known), and it prefers a song of
// the album that the tags name. Each song starts at a marker key, and artistKey and pictureKey
// are looked for between two markers.
static bool
PickPicture(const BString& json, const char* marker, const char* artistKey,
	const char* pictureKey, const BString& artist, const BString& album, BString& picture)
{
	BString needle;
	needle << "\"" << marker << "\"";
	BString artistLower = Lower(artist);
	BString albumLower = Lower(album);

	// the first round wants the album, the second one takes any album of the artist
	for (int32 round = 0; round < 2; round++) {
		if (round == 0 && albumLower.Length() == 0)
			continue;
		int32 start = json.FindFirst(needle);
		while (start >= 0) {
			int32 end = json.FindFirst(needle, start + needle.Length());
			BString chunk;
			json.CopyInto(chunk, start, end < 0 ? json.Length() - start : end - start);

			BString candidate;
			if (JsonString(chunk, pictureKey, 0, candidate)) {
				BString name;
				JsonString(chunk, artistKey, 0, name);
				bool artistMatches = artistLower.Length() == 0
					|| Lower(name).FindFirst(artistLower) >= 0;
				bool albumMatches = round == 1 || Lower(chunk).FindFirst(albumLower) >= 0;
				if (artistMatches && albumMatches) {
					picture = candidate;
					return true;
				}
			}
			start = end;
		}
	}
	// a song of another artist would show a wrong cover
	return false;
}


// ----------------------------------------------------------------------------- cache

static BString
CacheFolder()
{
	BPath path;
	if (SettingsFolder(path) != B_OK)
		return BString();
	path.Append("Nocturne/covers");
	create_directory(path.Path(), 0755);
	return BString(path.Path());
}


// The cache file's name: the songs of an album share one cover, a song without an album
// has its own.
static BString
CacheName(const char* artist, const char* album, const char* title)
{
	BString key(Lower(BString(artist)));
	key << "|";
	if (album != NULL && album[0] != '\0')
		key << Lower(BString(album));
	else
		key << Lower(CleanTitle(title));

	uint64_t hash = 14695981039346656037ULL;
	for (int32 i = 0; i < key.Length(); i++) {
		hash ^= static_cast<unsigned char>(key[i]);
		hash *= 1099511628211ULL;
	}
	char name[32];
	snprintf(name, sizeof(name), "%016llx", static_cast<unsigned long long>(hash));
	return BString(name);
}


static bool
FileExists(const BString& path)
{
	BEntry entry(path.String());
	return entry.InitCheck() == B_OK && entry.Exists();
}


// A picture file in the song's folder that has a cover's name.
static bool
FolderCover(const char* folder, BString& path)
{
	if (folder == NULL || folder[0] == '\0')
		return false;
	BDirectory directory(folder);
	if (directory.InitCheck() != B_OK)
		return false;

	static const char* kNames[] = {"cover", "folder", "front", "album", "albumart"};
	static const char* kExtensions[] = {".jpg", ".jpeg", ".png"};
	entry_ref ref;
	while (directory.GetNextRef(&ref) == B_OK) {
		BString name = Lower(BString(ref.name));
		for (size_t i = 0; i < sizeof(kNames) / sizeof(kNames[0]); i++) {
			for (size_t j = 0; j < sizeof(kExtensions) / sizeof(kExtensions[0]); j++) {
				BString wanted(kNames[i]);
				wanted << kExtensions[j];
				if (name == wanted) {
					BPath found(&ref);
					path = found.Path();
					return true;
				}
			}
		}
	}
	return false;
}


// ---------------------------------------------------------------------------- services

// iTunes: a search by the song's words gives its album's picture at 100 pixels, and the same
// address takes a larger size. The album's name narrows the search; when that finds nothing,
// the words of the song alone are tried.
static bool
ITunesPicture(const BString& artist, const BString& album, const BString& title, BString& url)
{
	for (int32 round = 0; round < 2; round++) {
		if (round == 0 && album.Length() == 0)
			continue;
		BString words(artist);
		if (words.Length() > 0)
			words << " ";
		words << title;
		if (round == 0)
			words << " " << album;

		BString search("https://itunes.apple.com/search?media=music&entity=song&limit=10&term=");
		search << UrlEncode(words.String());
		BString json;
		BString picture;
		if (FetchText(search, json) == B_OK && PickPicture(json, "wrapperType", "artistName",
				"artworkUrl100", artist, album, picture)) {
			picture.ReplaceFirst("100x100bb", "600x600bb");
			url = picture;
			return true;
		}
	}
	return false;
}


// Deezer: the same kind of search; its answer holds a 500 pixel cover.
static bool
DeezerPicture(const BString& artist, const BString& album, const BString& title, BString& url)
{
	for (int32 round = 0; round < 2; round++) {
		if (round == 0 && album.Length() == 0)
			continue;
		BString query;
		if (artist.Length() > 0)
			query << "artist:\"" << artist << "\" ";
		query << "track:\"" << title << "\"";
		if (round == 0)
			query << " album:\"" << album << "\"";

		BString search("https://api.deezer.com/search?limit=10&q=");
		search << UrlEncode(query.String());
		BString json;
		BString picture;
		if (FetchText(search, json) == B_OK && PickPicture(json, "readable", "name",
				"cover_big", artist, album, picture)) {
			url = picture;
			return true;
		}
	}
	return false;
}


// MusicBrainz knows the releases of a recording, and the Cover Art Archive holds their front
// pictures. A release may have none, so the first few are tried.
static bool
MusicBrainzPicture(const BString& artist, const BString& album, const BString& title,
	const BString& cacheFile)
{
	BString query;
	BString search("https://musicbrainz.org/ws/2/");
	if (album.Length() > 0) {
		search << "release/?fmt=json&limit=3&query=";
		query << "release:\"" << album << "\"";
	} else {
		search << "recording/?fmt=json&limit=1&query=";
		query << "recording:\"" << title << "\"";
	}
	if (artist.Length() > 0)
		query << " AND artist:\"" << artist << "\"";
	search << UrlEncode(query.String());

	BString json;
	if (FetchText(search, json) != B_OK)
		return false;

	// a release is an object that starts with its id, right after a bracket or a comma
	int32 from = json.FindFirst("\"releases\"");
	if (album.Length() > 0)
		from = 0;
	if (from < 0)
		return false;
	int32 tried = 0;
	for (;;) {
		int32 at = json.FindFirst("{\"id\":\"", from);
		if (at < 0 || tried >= kMaxCandidates)
			break;
		from = at + 7;
		if (at == 0 || (json[at - 1] != '[' && json[at - 1] != ','))
			continue;
		BString id;
		json.CopyInto(id, from, 36);
		BString url("https://coverartarchive.org/release/");
		url << id << "/front-500";
		tried++;
		if (FetchFile(url, cacheFile) == B_OK)
			return true;
	}
	return false;
}


// Downloads the picture to the cache file. A small answer is an error page, not a picture.
static bool
Download(const BString& url, const BString& cacheFile)
{
	if (FetchFile(url, cacheFile) != B_OK)
		return false;
	BEntry entry(cacheFile.String());
	off_t size = 0;
	if (entry.GetSize(&size) != B_OK || size < 1000) {
		entry.Remove();
		return false;
	}
	return true;
}


status_t
FindCover(const char* artist, const char* album, const char* title, const char* folder,
	bool online, BString& path)
{
	BString cache = CacheFolder();
	BString cacheFile;
	if (cache.Length() > 0) {
		cacheFile << cache << "/" << CacheName(artist, album, title) << ".img";
		if (FileExists(cacheFile)) {
			path = cacheFile;
			return B_OK;
		}
	}
	if (FolderCover(folder, path))
		return B_OK;
	if (!online || cacheFile.Length() == 0)
		return B_ENTRY_NOT_FOUND;

	BString artistText(artist);
	BString albumText(album);
	BString titleText = CleanTitle(title);
	if (titleText.Length() == 0 && albumText.Length() == 0)
		return B_ENTRY_NOT_FOUND;

	BString url;
	if (ITunesPicture(artistText, albumText, titleText, url) && Download(url, cacheFile)) {
		path = cacheFile;
		return B_OK;
	}
	if (DeezerPicture(artistText, albumText, titleText, url) && Download(url, cacheFile)) {
		path = cacheFile;
		return B_OK;
	}
	if (MusicBrainzPicture(artistText, albumText, titleText, cacheFile)) {
		BEntry entry(cacheFile.String());
		off_t size = 0;
		if (entry.GetSize(&size) == B_OK && size >= 1000) {
			path = cacheFile;
			return B_OK;
		}
		entry.Remove();
	}
	return B_ENTRY_NOT_FOUND;
}


}	// namespace Nocturne
