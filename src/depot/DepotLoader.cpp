/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DepotLoader.h"

#include <ctype.h>
#include <stdio.h>
#include <set>

#include <Message.h>
#include <OS.h>
#include <String.h>
#include <package/PackageInfo.h>
#include <package/PackageInfoSet.h>
#include <package/PackageRoster.h>

#include "DepotDefs.h"
#include "DepotFetch.h"
#include "IconArchive.h"
#include "InstallOutput.h"
#include "NocturneLog.h"
#include "PackageCatalog.h"


using namespace BPackageKit;


namespace {

struct LoadRequest {
	BMessenger	target;
	bool		force;
};


void
SendStatus(const BMessenger& target, const char* text)
{
	BMessage message(kMsgLoadStatus);
	message.AddString("text", text);
	target.SendMessage(&message);
}


void
ReadInstalled(std::set<BString>& installed)
{
	BPackageRoster roster;
	const BPackageInstallationLocation locations[] = {B_PACKAGE_INSTALLATION_LOCATION_SYSTEM,
		B_PACKAGE_INSTALLATION_LOCATION_HOME};
	for (size_t i = 0; i < sizeof(locations) / sizeof(locations[0]); i++) {
		BPackageInfoSet packages;
		if (roster.GetActivePackages(locations[i], packages) != B_OK)
			continue;
		BPackageInfoSet::Iterator iterator = packages.GetIterator();
		for (;;) {
			const BPackageInfo* info = iterator.Next();
			if (info == NULL)
				break;
			installed.insert(info->Name());
		}
	}
}


int32
LoadThread(void* data)
{
	LoadRequest* request = static_cast<LoadRequest*>(data);
	BMessenger target = request->target;
	bool force = request->force;
	delete request;

	BPath folder;
	if (Nocturne::DepotCacheFolder(folder) != B_OK) {
		Nocturne::Log::Error("depot: no cache folder");
		SendStatus(target, "Cannot make the folder for the downloads.");
		return B_ERROR;
	}
	BPath packagesFile(folder);
	packagesFile.Append("packages.json.gz");
	BPath iconsFile(folder);
	iconsFile.Append("icons.tar.gz");

	SendStatus(target, "Getting the list of packages\xe2\x80\xa6");
	if (Nocturne::FetchFile(Nocturne::kDepotPackagesUrl, packagesFile.Path(), kMaxAgeSeconds,
			force) != B_OK)
		Nocturne::Log::Error("depot: the list of packages was not downloaded");

	PackageCatalog* catalog = new PackageCatalog();
	SendStatus(target, "Reading the packages\xe2\x80\xa6");
	if (catalog->LoadFile(packagesFile.Path()) != B_OK) {
		Nocturne::Log::Error("depot: the list of packages cannot be read");
		delete catalog;
		BMessage failed(kMsgLoaded);
		failed.AddString("error", "The list of packages could not be loaded. Is the "
			"network connected?");
		target.SendMessage(&failed);
		return B_ERROR;
	}
	Nocturne::Log::Info("depot: %d packages", static_cast<int>(catalog->CountPackages()));

	SendStatus(target, "Getting the icons\xe2\x80\xa6");
	if (Nocturne::FetchFile(Nocturne::kDepotIconsUrl, iconsFile.Path(), kMaxAgeSeconds,
			force) != B_OK)
		Nocturne::Log::Error("depot: the icons were not downloaded");
	IconArchive* icons = new IconArchive();
	icons->Load(iconsFile.Path());

	std::set<BString>* installed = new std::set<BString>();
	ReadInstalled(*installed);

	BMessage done(kMsgLoaded);
	done.AddPointer("catalog", catalog);
	done.AddPointer("icons", icons);
	done.AddPointer("installed", installed);
	if (target.SendMessage(&done) != B_OK) {
		delete catalog;
		delete icons;
		delete installed;
	}
	return B_OK;
}

int32
RefreshThread(void* data)
{
	BMessenger* target = static_cast<BMessenger*>(data);
	// pkgman prints its progress; it is not shown, only whether it worked
	FILE* pipe = popen("pkgman refresh 2>&1", "r");
	status_t result = B_ERROR;
	if (pipe != NULL) {
		char buffer[512];
		for (;;) {
			if (fread(buffer, 1, sizeof(buffer), pipe) == 0)
				break;
		}
		result = pclose(pipe) == 0 ? B_OK : B_ERROR;
	}
	if (result != B_OK)
		Nocturne::Log::Error("depot: pkgman refresh failed");
	BMessage done(kMsgRepositoriesRefreshed);
	done.AddInt32("result", result);
	target->SendMessage(&done);
	delete target;
	return B_OK;
}

struct InstallRequest {
	BMessenger	target;
	BString		name;
	bool		remove;
};


// The files a package puts in the system, one path to a line, from the package file. Empty when
// there is no such file. The name has been checked: it holds no more than letters, digits and
// _ - + .
void
SendPackageFiles(const BMessenger& target, const char* name)
{
	BString command("package list -p /boot/system/packages/'");
	command << name << "'-[0-9]*.hpkg 2>/dev/null";
	FILE* pipe = popen(command.String(), "r");
	if (pipe == NULL)
		return;
	BMessage files(kMsgInstallFiles);
	BString line;
	for (;;) {
		int character = fgetc(pipe);
		if (character == '\n' || character == EOF) {
			if (line.Length() > 0)
				files.AddString("file", line);
			line = "";
			if (character == EOF)
				break;
		} else
			line << static_cast<char>(character);
	}
	pclose(pipe);
	target.SendMessage(&files);
}


int32
InstallThread(void* data)
{
	InstallRequest* request = static_cast<InstallRequest*>(data);
	BString command;
	command << (request->remove ? "pkgman uninstall -y '" : "pkgman install -y '")
		<< request->name << "' 2>&1";
	// what a removal takes away is known only before it
	if (request->remove)
		SendPackageFiles(request->target, request->name);
	BString output;
	status_t result = B_ERROR;
	FILE* pipe = popen(command.String(), "r");
	if (pipe != NULL) {
		BString line;
		int32 escape = 0;
		for (;;) {
			int character = fgetc(pipe);
			if (FeedInstallOutput(character, escape, line)) {
				if (line.Trim().Length() > 0) {
					BMessage progress(kMsgInstallLine);
					progress.AddString("line", line);
					request->target.SendMessage(&progress);
					// only the end is of use: it says what went wrong
					output << line << '\n';
					if (output.Length() > 2000)
						output.Remove(0, output.Length() - 1000);
				}
				line = "";
			}
			if (character == EOF)
				break;
		}
		result = pclose(pipe) == 0 ? B_OK : B_ERROR;
	}
	if (result != B_OK) {
		Nocturne::Log::Error("depot: %s %s failed", request->remove ? "removing" : "installing",
			request->name.String());
		Nocturne::Log::Error("depot: %s", output.String());
	} else {
		Nocturne::Log::Info("depot: %s %s", request->remove ? "removed" : "installed",
			request->name.String());
		if (!request->remove)
			SendPackageFiles(request->target, request->name);
	}

	// the last line that says something
	output.Trim();
	int32 lineStart = output.FindLast('\n');
	BString last;
	output.CopyInto(last, lineStart + 1, output.Length() - lineStart - 1);
	BMessage done(kMsgInstallDone);
	done.AddString("package", request->name);
	done.AddBool("remove", request->remove);
	done.AddInt32("result", result);
	done.AddString("output", last);
	request->target.SendMessage(&done);
	delete request;
	return B_OK;
}

}	// namespace


void
DepotLoader::ChangePackage(const BMessenger& target, const char* name, bool remove)
{
	// the name goes into a shell command: depot names are plain, anything else is not started
	for (const char* c = name; *c != '\0'; c++) {
		if (!isalnum(static_cast<unsigned char>(*c)) && *c != '_' && *c != '-' && *c != '+'
			&& *c != '.') {
			BMessage failed(kMsgInstallDone);
			failed.AddString("package", name);
			failed.AddBool("remove", remove);
			failed.AddInt32("result", B_BAD_VALUE);
			failed.AddString("output", "The name of the package is not valid.");
			target.SendMessage(&failed);
			return;
		}
	}
	InstallRequest* request = new InstallRequest;
	request->target = target;
	request->name = name;
	request->remove = remove;
	thread_id thread = spawn_thread(InstallThread, "depot install", B_NORMAL_PRIORITY, request);
	if (thread < 0) {
		delete request;
		return;
	}
	resume_thread(thread);
}


void
DepotLoader::RefreshRepositories(const BMessenger& target)
{
	BMessenger* copy = new BMessenger(target);
	thread_id thread = spawn_thread(RefreshThread, "depot refresh", B_NORMAL_PRIORITY, copy);
	if (thread < 0) {
		delete copy;
		return;
	}
	resume_thread(thread);
}


void
DepotLoader::Start(const BMessenger& target, bool force)
{
	LoadRequest* request = new LoadRequest;
	request->target = target;
	request->force = force;
	thread_id thread = spawn_thread(LoadThread, "depot loader", B_NORMAL_PRIORITY, request);
	if (thread < 0) {
		delete request;
		return;
	}
	resume_thread(thread);
}
