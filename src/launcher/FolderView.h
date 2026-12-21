/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_VIEW_H
#define FOLDER_VIEW_H


#include <ObjectList.h>
#include <SupportDefs.h>
#include <TextControl.h>
#include <View.h>

#include "NocturneApps.h"


class LauncherWindow;

class FolderView : public BView {
public:
	FolderView(LauncherWindow* owner);
	virtual ~FolderView();
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage*);
	virtual void MouseUp(BPoint where);

	void SetCatalog(const Nocturne::AppCatalog* catalog);
	void SetQuery(const char* query);
	void Reset();
	bool HasContent() const;
	void Move(int32 deltaX, int32 deltaY);
	void OpenSelected();
	float PreferredHeight() const;
	void Select(int32 group);
	// The most the view may grow to; what does not fit scrolls with the mouse wheel.
	void SetMaxHeight(float height);
	virtual void MessageReceived(BMessage* message);

	// Renaming a folder in place, from its context menu or with F2.
	void BeginRename();
	void CommitRename();
	void CancelRename();
	bool IsEditing() const;

private:
	struct Folder {
		int32 group;
		int32 total;
		BObjectList<const Nocturne::AppEntry, false> apps;

		Folder()
			:
			apps(10)
		{
		}
	};

	void _Rebuild();
	BRect _TileRect(int32 index) const;
	int32 _IndexAt(BPoint where) const;
	void _DrawTile(const Folder* folder, BRect rect, bool selected);
	void _DrawIcon(const Nocturne::AppEntry* app, BRect rect);
	void _DrawScrollIndicator();
	void _DrawPlusTile(BRect rect, bool selected);
	static bool _IsFileDrag(const BMessage* message);
	void _DrawDrag();
	bool _HasPlusTile() const;
	int32 _TileCount() const;
	const Nocturne::AppEntry* _AppIconAt(int32 index, BPoint where) const;
	void _FolderMenu(int32 index, BPoint where);
	void _NewFolder();
	float _ContentHeight() const;
	void _ClampScroll();
	void _ScrollToSelected();

private:
	LauncherWindow* fOwner;
	const Nocturne::AppCatalog* fCatalog;
	BString fQuery;
	BObjectList<Folder, true> fFolders;
	int32 fSelected;
	BTextControl* fEditor;
	int32 fEditGroup;
	BString fNote;
	// a press on a folder or on one of the application icons on it: it opens the folder on
	// release, or drags the folder (to another place in the order) or the application (to
	// another folder) once the mouse has moved
	int32 fPressIndex;
	const Nocturne::AppEntry* fPressApp;
	BPoint fPressPoint;
	BPoint fDragPoint;
	bool fDragging;
	int32 fDropIndex;
	// the folder that files dragged in from outside are over, -1 for none
	int32 fRefDropIndex;
	float fMaxHeight;
	float fScrollY;
};


#endif	// FOLDER_VIEW_H
