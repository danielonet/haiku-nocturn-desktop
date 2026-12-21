/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_VIEW_H
#define DOCK_VIEW_H


#include <vector>

#include <Bitmap.h>
#include <FilePanel.h>
#include <Menu.h>
#include <Message.h>
#include <MessageRunner.h>
#include <OS.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "DockTile.h"
#include "DockWindows.h"
#include "NocturneSettings.h"


class DockView : public BView {
public:
	DockView();
	virtual ~DockView();
	virtual void AttachedToWindow();

	virtual void FrameResized(float, float);
	virtual void Draw(BRect update);
	virtual void MouseDown(BPoint where);
	virtual void MouseUp(BPoint where);
	virtual void MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage);
	virtual void MessageReceived(BMessage* message);
	void Rebuild();
	float PreferredWidth() const;

private:
	void _Layout();
	void _Place();
	void _ScrollBy(int32 steps);
	int32 _ArrowAt(BPoint where) const;
	void _AddOptions(BMenu* menu);
	void _TakeWindows(Tile& tile, const std::vector<WindowEntry>& windows,

		std::vector<bool>& taken, const BString& signature, const char* title = NULL);
	BPoint _MenuPoint(BPoint where) const;
	bool _HandleOption(const BMessage* message);
	void _WatchTick();
	void _SlideTo(float top);
	void _SetHidden(bool hidden);
	time_t _SettingsTime() const;
	BRect TileRect(int32 index) const;
	int32 TileAt(BPoint where) const;
	void Activate(const Tile& tile);
	BString _ClickKey(const Tile& tile) const;
	bool _IsDoubleClick(const Tile& tile) const;
	std::vector<WindowEntry> _WindowsOf(const Tile& tile) const;
	void _MoveToDesktop(const std::vector<WindowEntry>& windows, int32 desktop);
	void LoadItems();
	void SaveItems();
	bool AddItem(const DockItem& item, int32 position);
	bool AddRef(const entry_ref& ref, int32 position);
	void RemoveItem(int32 itemIndex);
	void MoveItem(int32 from, int32 to);
	int32 InsertionIndexAt(BPoint where) const;
	float InsertionX(int32 insertionIndex) const;
	void ShowTileMenu(int32 tileIndex, BPoint where);
	void ShowAddPanel();
	void CaptureCorners();
	void StartDrag(int32 tileIndex);

	std::vector<Tile> fTiles;
	std::vector<DockItem> fItems;
	int32 fHover;
	int32 fPressedTile;
	BPoint fPressPoint;
	bool fDragging;
	int32 fDropIndex;
	// where a dragged item would go, -1 when nothing is dragged over the dock
	BFilePanel* fAddPanel;
	BBitmap* fCorners[4];
	BBitmap* fBackdrop;
	int32 fTransparency;
	bool fCornersWanted;
	Nocturne::Settings fSettings;
	std::vector<BRect> fRects;
	// where each tile is drawn now, an invalid rect for tiles scrolled out of sight
	int32 fScroll;
	// the first tile after the start button that is in sight
	bool fOverflow;
	bool fMoreBefore;
	bool fMoreAfter;
	float fContentRight;
	BRect fHandleRect;
	bool fMovingHandle;
	float fGrabX;
	int32 fOffset;
	// how far the user moved the dock from the middle of the screen
	BString fWindowSignature;
	BString fBehindSignature;
	BString fPendingSignature;
	BMessageRunner* fWatcher;
	float fTile;
	// the side of a tile: 36, 40 or 56 for the small, medium and large dock
	bool fAutoHide;
	bool fCoverHide;
	bool fHidden;
	int32 fOutsideTicks;
	time_t fSettingsTime;
	// the tile last clicked, to tell a double click, which closes a running app
	BString fLastClickKey;
	bool fLastClickRunning;
	bigtime_t fLastClickTime;
};


#endif	// DOCK_VIEW_H
