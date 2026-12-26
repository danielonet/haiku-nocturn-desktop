/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DOCK_VIEW_H
#define DOCK_VIEW_H


#include <map>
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

#include "DockMagnifier.h"
#include "DockTile.h"
#include "DockWindows.h"
#include "LaunchTracker.h"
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
	int32 _EdgeAt(BPoint where) const;
	void _WatchEdge(BPoint where);
	void _StopEdge();
	void _EdgeTick();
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
	BRect _DrawRect(int32 index) const;
	float _Growth() const;
	int32 _MagnetAt(BPoint where) const;
	void _SetMagnet(int32 index);
	void _MagnifyTick();
	void _StartLaunch(const BString& signature);
	void _LaunchTick();
	bool _IsLaunching(const Tile& tile) const;
	BBitmap* _RenderIcon(const Tile& tile, int32 size) const;
	const BBitmap* _IconAt(int32 index, int32 size);
	void _ClearIconSizes();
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
	float fSlack;
	// the room at both ends of the bar that the fisheye grows into, so the bar keeps its width
	int32 fLastShown;
	bool fMagnify;
	bool fMagnifyOn;
	// the fisheye is wanted, and the icons are big enough for it
	DockMagnifier fMagnifier;
	int32 fMagnet;
	BMessageRunner* fEdgeRunner;
	int32 fEdgeDirection;
	int32 fEdgeTicks;
	// the end of the dock the pointer rests at, and how long it has been there
	BMessageRunner* fMagnifyRunner;
	LaunchTracker fLaunching;
	BMessageRunner* fLaunchRunner;
		// ticks while an app starts, to blink its tile
	bigtime_t fMagnifyTime;
	std::vector<std::map<int32, BBitmap*> > fIconSizes;
	// the icons of each tile at the other sizes the fisheye draws, made when they are first needed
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
