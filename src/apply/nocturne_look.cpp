/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


// nocturne_look: switch the window decorator and control look.
//   nocturne_look nocturne   Nocturne decorator and control look (if installed)
//   nocturne_look stock      Haiku's own decorator and control look
//   nocturne_look decorator <name> | controllook <path>

#include <stdio.h>
#include <string.h>

#include <Application.h>
#include <DecoratorPrivate.h>
#include <FindDirectory.h>
#include <InterfacePrivate.h>
#include <Path.h>
#include <String.h>

#include "LookArguments.h"
#include "NocturneLog.h"
#include "NocturnePaths.h"
#include "NocturneSettings.h"

// A decorator is named by its full path; "Default" is Haiku's built-in one.
static status_t
SetDecorator(const char* name)
{
	BString path(name);
	if (path.FindFirst('/') < 0 && path != "Default") {
		BString relative("add-ons/decorators/");
		relative << name;
		BPath file;
		Nocturne::FindNocturneFile(relative.String(), file);
		path = file.Path();
	}
	status_t status = BPrivate::set_decorator(path);
	printf("decorator %s: %s\n", name, strerror(status));
	return status;
}


static status_t
SetControlLook(const char* path)
{
	status_t status = BPrivate::set_control_look(BString(path));
	printf("control look '%s': %s\n", path, strerror(status));
	return status;
}


static int
Run(int argc, char** argv)
{
	BApplication app("application/x-vnd.Nocturne-Look");
	if (argc < 2) {
		fprintf(stderr, "usage: nocturne_look nocturne|stock\n");
		return 1;
	}
	Nocturne::Settings s("appearance");
	s.Load();

	Nocturne::LookRequest request = Nocturne::ParseLookArguments(argc, argv);
	if (request.action == Nocturne::kLookNocturne || request.action == Nocturne::kLookStock) {
		bool nocturne = request.action == Nocturne::kLookNocturne;
		BPath path;
		Nocturne::FindNocturneFile("add-ons/control_look/NocturneControlLook", path);
		SetDecorator(nocturne ? "Nocturne" : "Default");
		SetControlLook(nocturne ? path.Path() : "");
		s.Set("look", nocturne ? "nocturne" : "stock");
		s.Save();
		return 0;
	}
	if (request.action == Nocturne::kLookDecorator)
		return SetDecorator(request.value.String()) == B_OK ? 0 : 1;
	if (request.action == Nocturne::kLookControlLook)
		return SetControlLook(request.value.String()) == B_OK ? 0 : 1;
	return 1;
}


int
main(int argc, char** argv)
{
	Nocturne::Log::Start("nocturne_look");
	BString arguments;
	for (int32 i = 1; i < argc; i++)
		arguments << " " << argv[i];
	Nocturne::Log::Info("run:%s", arguments.String());
	int result = 1;
	try {
		result = Run(argc, argv);
	} catch (...) {
		Nocturne::Log::Exception("main");
	}
	if (result != 0)
		Nocturne::Log::Error("failed with status %d", static_cast<int>(result));
	Nocturne::Log::Stop();
	return result;
}
