/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "NocturneApps.h"

#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <map>
#include <set>
#include <string>
#include <vector>

#include <AppFileInfo.h>
#include <Directory.h>
#include <File.h>
#include <FindDirectory.h>
#include <SymLink.h>
#include <NodeInfo.h>
#include <Path.h>

namespace Nocturne {

static const char* const kGroupNames[kAppGroupCount] = {
	"Internet and Mail",
	"Sound and Video",
	"Images and Documents",
	"Writing and Code",
	"Tools",
	"Disks and System",
	"Software",
	"Settings",
	"Games and Demos",
	"Nocturne",
	"Other"
};


struct KnownApp {
	const char* name;
	int32 group;
};


static const KnownApp kKnownApps[] = {
	{"WebPositive", kAppGroupInternet},
	{"Mail", kAppGroupInternet},
	{"Vision", kAppGroupInternet},
	{"People", kAppGroupInternet},
	{"RemoteDesktop", kAppGroupInternet},
	{"MediaPlayer", kAppGroupMedia},
	{"MidiPlayer", kAppGroupMedia},
	{"SoundRecorder", kAppGroupMedia},
	{"CodyCam", kAppGroupMedia},
	{"MediaConverter", kAppGroupMedia},
	{"ShowImage", kAppGroupDocuments},
	{"BePDF", kAppGroupDocuments},
	{"Icon-O-Matic", kAppGroupDocuments},
	{"WonderBrush", kAppGroupDocuments},
	{"Screenshot", kAppGroupDocuments},
	{"StyledEdit", kAppGroupWriting},
	{"Pe", kAppGroupWriting},
	{"Terminal", kAppGroupWriting},
	{"Debugger", kAppGroupWriting},
	{"TextSearch", kAppGroupWriting},
	{"GLInfo", kAppGroupWriting},
	{"DeskCalc", kAppGroupTools},
	{"CharacterMap", kAppGroupTools},
	{"Expander", kAppGroupTools},
	{"Magnify", kAppGroupTools},
	{"SerialConnect", kAppGroupTools},
	{"LaunchBox", kAppGroupTools},
	{"DriveSetup", kAppGroupSystem},
	{"DiskUsage", kAppGroupSystem},
	{"DiskProbe", kAppGroupSystem},
	{"Installer", kAppGroupSystem},
	{"BootManager", kAppGroupSystem},
	{"Devices", kAppGroupSystem},
	{"ActivityMonitor", kAppGroupSystem},
	{"ProcessController", kAppGroupSystem},
	{"PowerStatus", kAppGroupSystem},
	{"NetworkStatus", kAppGroupSystem},
	{"AboutSystem", kAppGroupSystem},
	{"Workspaces", kAppGroupSystem},
	{"AutoRaise", kAppGroupSystem},
	{"PoorMan", kAppGroupSystem},
	{"HaikuDepot", kAppGroupSoftware},
	{"SoftwareUpdater", kAppGroupSoftware},
	{"LegacyPackageInstaller", kAppGroupSoftware},
	{"Vitals", kAppGroupNocturne}
};

static const int32 kKnownAppCount = sizeof(kKnownApps) / sizeof(kKnownApps[0]);


static BBitmap*
LoadIcon(const entry_ref& ref)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, B_LARGE_ICON - 1, B_LARGE_ICON - 1), B_RGBA32);
	// packaged applications have no icon attribute, only the resource: read it first
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() == B_OK && appFileInfo.GetIcon(icon, B_LARGE_ICON) == B_OK)
		return icon;
	if (BNodeInfo::GetTrackerIcon(&ref, icon, B_LARGE_ICON) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


static int
CompareApps(const AppEntry* first, const AppEntry* second)
{
	return first->name.ICompare(second->name);
}


AppCatalog::AppCatalog(bool loadIcons)
	:
	fApps(100),
	fLoadIcons(loadIcons)
{
}


AppCatalog::~AppCatalog()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
}


void
AppCatalog::Scan()
{
	for (int32 i = 0; i < fApps.CountItems(); i++)
		delete fApps.ItemAt(i)->icon;
	fApps.MakeEmpty();

	_ScanFolder("/boot/system/apps", -1, 0);
	_ScanFolder("/boot/system/preferences", kAppGroupSettings, 0);
	_ScanFolder("/boot/system/demos", kAppGroupGames, 0);

	BPath path;
	if (find_directory(B_USER_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "config/apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_USER_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	if (find_directory(B_SYSTEM_NONPACKAGED_DIRECTORY, &path) == B_OK) {
		BPath apps(path.Path(), "apps");
		_ScanFolder(apps.Path(), -1, 0);
	}
	fApps.SortItems(CompareApps);
}


int32
AppCatalog::CountApps() const
{
	return fApps.CountItems();
}


const AppEntry*
AppCatalog::AppAt(int32 index) const
{
	return fApps.ItemAt(index);
}


const char*
AppCatalog::GroupName(int32 group)
{
	if (group < 0 || group >= kAppGroupCount)
		return "";
	return kGroupNames[group];
}


// Applications sit in a folder or one folder deeper (BePDF, Nocturne, a user's own app with
// its documentation next to it).
void
AppCatalog::_ScanFolder(const char* path, int32 forcedGroup, int32 depth)
{
	BDirectory directory(path);
	if (directory.InitCheck() != B_OK)
		return;

	BEntry entry;
	while (directory.GetNextEntry(&entry, false) == B_OK) {
		entry_ref ref;
		if (entry.GetRef(&ref) != B_OK || ref.name[0] == '.')
			continue;
		if (entry.IsDirectory()) {
			if (depth < 1) {
				BPath child;
				entry.GetPath(&child);
				_ScanFolder(child.Path(), forcedGroup, depth + 1);
			}
		} else if (entry.IsFile())
			_AddApp(ref, forcedGroup);
	}
}


void
AppCatalog::_AddApp(const entry_ref& ref, int32 forcedGroup)
{
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	char signature[B_MIME_TYPE_LENGTH];
	if (file.InitCheck() != B_OK || appFileInfo.GetSignature(signature) != B_OK)
		return;

	// the dock and the launcher are the shell around the folders, not something to start
	if (strcmp(ref.name, "NocturneDock") == 0 || strcmp(ref.name, "NocturneLauncher") == 0)
		return;
	if (_HasSignature(signature))
		return;

	int32 group = forcedGroup;
	if (group < 0) {
		group = kAppGroupOther;
		if (strncmp(ref.name, "Nocturne", 8) == 0)
			group = kAppGroupNocturne;
		for (int32 i = 0; i < kKnownAppCount; i++) {
			if (strcmp(kKnownApps[i].name, ref.name) == 0)
				group = kKnownApps[i].group;
		}
	}

	AppEntry* app = new AppEntry;
	app->name = ref.name;
	app->signature = signature;
	app->ref = ref;
	app->group = group;
	app->icon = fLoadIcons ? LoadIcon(ref) : NULL;
	fApps.AddItem(app);
}


bool
AppCatalog::_HasSignature(const BString& signature) const
{
	for (int32 i = 0; i < fApps.CountItems(); i++) {
		if (fApps.ItemAt(i)->signature == signature)
			return true;
	}
	return false;
}


// ------------------------------------------------------------------ folders

static const char* const kManifestName = ".nocturne-groups";


struct FolderState {
	// folder names Nocturne made
	std::set<std::string> folders;
	// "folder/name" to target, for the links Nocturne made
	std::map<std::string, std::string> links;
	// targets the user deleted a shortcut for
	std::set<std::string> hidden;
};


static status_t
ReadManifest(const BString& root, FolderState& state)
{
	BString path(root);
	path << '/' << kManifestName;
	FILE* file = fopen(path.String(), "r");
	if (file == NULL)
		return B_ENTRY_NOT_FOUND;

	char line[4096];
	while (fgets(line, sizeof(line), file) != NULL) {
		size_t length = strlen(line);
		if (length > 0 && line[length - 1] == '\n')
			line[length - 1] = '\0';
		char* first = strchr(line, '\t');
		if (first == NULL)
			continue;
		*first++ = '\0';
		if (strcmp(line, "folder") == 0)
			state.folders.insert(first);
		else if (strcmp(line, "hidden") == 0)
			state.hidden.insert(first);
		else if (strcmp(line, "link") == 0) {
			char* second = strchr(first, '\t');
			if (second == NULL)
				continue;
			*second++ = '\0';
			state.links[first] = second;
		}
	}
	fclose(file);
	return B_OK;
}


static status_t
WriteManifest(const BString& root, const FolderState& state)
{
	BString path(root);
	path << '/' << kManifestName;
	FILE* file = fopen(path.String(), "w");
	if (file == NULL)
		return B_ERROR;

	fprintf(file, "# Made by Nocturne. Do not edit: Remove Nocturne deletes what is listed here.\n");
	for (std::set<std::string>::const_iterator it = state.folders.begin();
		it != state.folders.end(); ++it)
		fprintf(file, "folder\t%s\n", it->c_str());
	for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
		it != state.links.end(); ++it)
		fprintf(file, "link\t%s\t%s\n", it->first.c_str(), it->second.c_str());
	for (std::set<std::string>::const_iterator it = state.hidden.begin();
		it != state.hidden.end(); ++it)
		fprintf(file, "hidden\t%s\n", it->c_str());
	fclose(file);
	return B_OK;
}


// Every symbolic link under the root, one folder deep: "folder/name" to its target.
static void
FindLinks(const BString& root, std::map<std::string, std::string>& found)
{
	BDirectory top(root.String());
	BEntry folderEntry;
	while (top.GetNextEntry(&folderEntry, false) == B_OK) {
		char folderName[B_FILE_NAME_LENGTH];
		if (!folderEntry.IsDirectory() || folderEntry.GetName(folderName) != B_OK)
			continue;
		BDirectory folder(&folderEntry);
		BEntry linkEntry;
		while (folder.GetNextEntry(&linkEntry, false) == B_OK) {
			char linkName[B_FILE_NAME_LENGTH];
			if (!linkEntry.IsSymLink() || linkEntry.GetName(linkName) != B_OK)
				continue;
			BSymLink link(&linkEntry);
			char target[B_PATH_NAME_LENGTH];
			if (link.ReadLink(target, sizeof(target)) < 0)
				continue;
			found[std::string(folderName) + "/" + linkName] = target;
		}
	}
}


status_t
AppFolders::GetRoot(BString* path)
{
	BPath settings;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &settings) != B_OK)
		return B_ERROR;
	*path = settings.Path();
	*path << "/Nocturne/Applications";
	return B_OK;
}


status_t
AppFolders::Sync(const AppCatalog& catalog)
{
	BString root;
	if (GetRoot(&root) != B_OK || create_directory(root.String(), 0755) != B_OK)
		return B_ERROR;

	FolderState state;
	ReadManifest(root, state);

	std::map<std::string, std::string> found;
	FindLinks(root, found);
	// where each target sits now, wherever the user put it
	std::map<std::string, std::string> placeOfTarget;
	for (std::map<std::string, std::string>::const_iterator it = found.begin(); it != found.end();
		++it)
		placeOfTarget[it->second] = it->first;

	std::set<std::string> wanted;
	for (int32 i = 0; i < catalog.CountApps(); i++) {
		const AppEntry* app = catalog.AppAt(i);
		BPath target(&app->ref);
		std::string targetPath = target.Path();
		wanted.insert(targetPath);

		if (placeOfTarget.count(targetPath) > 0 || state.hidden.count(targetPath) > 0)
			continue;

		// a link Nocturne made that is gone, with the application still here: the user
		// deleted it, so it does not come back
		bool deleted = false;
		for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
			it != state.links.end(); ++it) {
			if (it->second == targetPath)
				deleted = true;
		}
		if (deleted) {
			state.hidden.insert(targetPath);
			continue;
		}

		std::string folderName = AppCatalog::GroupName(app->group);
		BString folderPath(root);
		folderPath << '/' << folderName.c_str();
		struct stat folderStat;
		if (stat(folderPath.String(), &folderStat) != 0) {
			if (create_directory(folderPath.String(), 0755) != B_OK)
				continue;
			state.folders.insert(folderName);
		}
		std::string key = folderName + "/" + app->name.String();
		for (int32 number = 2; found.count(key) > 0; number++) {
			BString numbered;
			numbered << folderName.c_str() << '/' << app->name << ' ' << number;
			key = numbered.String();
		}
		BString linkPath(root);
		linkPath << '/' << key.c_str();
		if (symlink(targetPath.c_str(), linkPath.String()) != 0)
			continue;
		found[key] = targetPath;
		state.links[key] = targetPath;
	}

	// links that Nocturne made for applications that are gone
	for (std::map<std::string, std::string>::iterator it = state.links.begin();
		it != state.links.end();) {
		if (wanted.count(it->second) > 0) {
			++it;
			continue;
		}
		BString linkPath(root);
		linkPath << '/' << it->first.c_str();
		struct stat linkStat;
		if (lstat(linkPath.String(), &linkStat) == 0 && S_ISLNK(linkStat.st_mode))
			unlink(linkPath.String());
		state.links.erase(it++);
	}
	// and the links the user moved: the manifest follows them
	for (std::map<std::string, std::string>::iterator it = state.links.begin();
		it != state.links.end();) {
		std::map<std::string, std::string>::const_iterator place = found.find(it->first);
		if (place != found.end() && place->second == it->second) {
			++it;
			continue;
		}
		std::map<std::string, std::string>::const_iterator moved
			= placeOfTarget.find(it->second);
		if (moved != placeOfTarget.end())
			state.links[moved->second] = it->second;
		state.links.erase(it++);
	}

	// folders Nocturne made that are empty now
	for (std::set<std::string>::iterator it = state.folders.begin(); it != state.folders.end();) {
		BString folderPath(root);
		folderPath << '/' << it->c_str();
		if (rmdir(folderPath.String()) == 0)
			state.folders.erase(it++);
		else
			++it;
	}

	return WriteManifest(root, state);
}


static void
RemoveLinksIn(const BString& folderPath, BString* left)
{
	BDirectory folder(folderPath.String());
	BEntry entry;
	std::vector<BString> links;
	while (folder.GetNextEntry(&entry, false) == B_OK) {
		BPath path;
		if (entry.GetPath(&path) != B_OK)
			continue;
		if (entry.IsSymLink())
			links.push_back(path.Path());
		else
			*left << path.Path() << '\n';
	}
	for (size_t i = 0; i < links.size(); i++)
		unlink(links[i].String());
}


status_t
AppFolders::Remove(BString* left)
{
	BString root;
	if (GetRoot(&root) != B_OK)
		return B_ERROR;
	struct stat rootStat;
	if (lstat(root.String(), &rootStat) != 0)
		return B_OK;

	FolderState state;
	bool known = ReadManifest(root, state) == B_OK;

	if (known) {
		for (std::map<std::string, std::string>::const_iterator it = state.links.begin();
			it != state.links.end(); ++it) {
			BString linkPath(root);
			linkPath << '/' << it->first.c_str();
			struct stat linkStat;
			// only ever a link: a regular file here is the user's
			if (lstat(linkPath.String(), &linkStat) == 0 && S_ISLNK(linkStat.st_mode))
				unlink(linkPath.String());
		}
		for (std::set<std::string>::const_iterator it = state.folders.begin();
			it != state.folders.end(); ++it) {
			BString folderPath(root);
			folderPath << '/' << it->c_str();
			if (rmdir(folderPath.String()) != 0 && left != NULL) {
				struct stat folderStat;
				if (stat(folderPath.String(), &folderStat) == 0)
					*left << folderPath << '\n';
			}
		}
		BString manifest(root);
		manifest << '/' << kManifestName;
		unlink(manifest.String());
	} else {
		// no manifest: take away only links, in the folders directly under the root
		BDirectory top(root.String());
		BEntry entry;
		std::vector<BString> folders;
		while (top.GetNextEntry(&entry, false) == B_OK) {
			BPath path;
			if (entry.IsDirectory() && entry.GetPath(&path) == B_OK)
				folders.push_back(path.Path());
		}
		for (size_t i = 0; i < folders.size(); i++) {
			RemoveLinksIn(folders[i], left);
			rmdir(folders[i].String());
		}
	}

	if (rmdir(root.String()) != 0 && left != NULL)
		*left << root << '\n';
	return B_OK;
}

}	// namespace Nocturne
