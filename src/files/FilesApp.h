/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FILES_APP_H
#define FILES_APP_H


#include <Application.h>

#include "NocturneLog.h"


class FilesApp : public BApplication {
public:
	NOCTURNE_GUARDED_DISPATCH(BApplication, "FilesApp")
								FilesApp();

	virtual	void				ReadyToRun();
	virtual	void				RefsReceived(BMessage* message);
	virtual	void				ArgvReceived(int32 argc, char** argv);

private:
			void				_Show(const entry_ref& ref);
			void				_ShowPath(const char* path);

			bool				fShown;
};


#endif	// FILES_APP_H
