/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SCANNER_H
#define SCANNER_H


// Reads a volume into a tree of folders and files with their sizes, on its own thread.

#include <Messenger.h>
#include <ObjectList.h>
#include <OS.h>
#include <String.h>


static const uint32 kMsgScanProgress = 'Sprg';
static const uint32 kMsgScanDone = 'Sdon';


// System folders and the folders Haiku itself needs are never moved to the Trash from here.
bool							IsProtectedPath(const BString& path);


struct Node {
								Node(const char* name, Node* parent, bool folder);

			BString				Path() const;
			// takes "node" out of the tree and its size off all folders above it
			void				Remove(Node* node);

			BString				name;
			off_t				size;
			int32				files;
			bool				folder;
			Node*				parent;
			BObjectList<Node, true> children;
				// largest first
};


class Scan {
public:
								// "path" is where the volume is mounted
								Scan(const char* path, const BMessenger& target);
								~Scan();

			status_t			Start();
			// Hands the finished tree over to the caller; NULL while the scan runs.
			Node*				TakeResult();

private:
	static	int32				_Run(void* data);
			void				_Read(const char* path, Node* folder, dev_t device,
									bool mounted);
			void				_Report(const char* path);

			BString				fPath;
			BMessenger			fTarget;
			thread_id			fThread;
			int32				fCancel;
			int32				fDone;
			Node*				fResult;
			int32				fFiles;
			off_t				fBytes;
			bigtime_t			fLastReport;
};


#endif	// SCANNER_H
