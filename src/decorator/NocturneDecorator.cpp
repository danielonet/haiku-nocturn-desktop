/*
 * Copyright 2001-2020 Haiku, Inc.
 * Distributed under the terms of the MIT License.
 *
 * Authors:
 *		Stephan Aßmus, superstippi@gmx.de
 *		DarkWyrm, bpmagic@columbus.rr.com
 *		Ryan Leavengood, leavengood@gmail.com
 *		Philippe Saint-Pierre, stpere@gmail.com
 *		John Scipione, jscipione@gmail.com
 *		Ingo Weinhold, ingo_weinhold@gmx.de
 *		Clemens Zeidler, haiku@clemens-zeidler.de
 *		Joseph Groover <looncraz@looncraz.net>
 *		Nahuel Tello <nhtello@unarix.com.ar>
 */


/*!	Nocturne decorator: a tab with the app's icon and the title at the left,
	a frame in the tab's color, and minimize, zoom and close as small boxes of
	their own at the right, with the desktop between them. Derived from Haiku's
	FlatDecorator (MIT License, see the authors above). Every color comes from the system colors, so the dark and sepia
	palettes work by changing colors only. */


#include "NocturneDecorator.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <stdio.h>
#include <string.h>

#include <Autolock.h>
#include <Debug.h>
#include <FindDirectory.h>
#include <GradientLinear.h>
#include <Path.h>
#include <Rect.h>
#include <Region.h>
#include <View.h>

#include <WindowPrivate.h>

#include "BitmapDrawingEngine.h"
#include "AppIconCache.h"
#include "Desktop.h"
#include "DesktopSettings.h"
#include "DrawingEngine.h"
#include "DrawState.h"
#include "FontManager.h"
#include "NocturneHeader.h"
#include "NocturneTab.h"
#include "PatternHandler.h"
#include "ServerBitmap.h"
#include "ServerWindow.h"
#include "Window.h"


//#define DEBUG_DECORATOR
#ifdef DEBUG_DECORATOR
#	define STRACE(x) printf x
#else
#	define STRACE(x) ;
#endif


static const float kBorderResizeLength = 48.0;

// Pixels to cut from a rounded corner, from its outer row inwards: a tab's corners have a radius
// of 6, those of the window's frame and of the button boxes one of 3.
static const int32 kTabCut[] = {4, 2, 1, 1};
static const int32 kTabCutRows = 4;
static const int32 kSmallCut[] = {2, 1};
static const int32 kSmallCutRows = 2;


// The square at the window's bottom right corner that holds the resize wedge.
static BRect
ResizeCorner(const BRect& bottomBorder)
{
	return BRect(bottomBorder.right - kBorderResizeLength + 1,
		bottomBorder.bottom - kBorderResizeLength + 1, bottomBorder.right, bottomBorder.bottom);
}


// Takes the corners of a rectangle out of a region.
static void
CutCorners(BRegion* region, const BRect& rect, const int32* cut, int32 rows, bool leftTop,
	bool rightTop, bool bottom)
{
	for (int32 row = 0; row < rows; row++) {
		float y = rect.top + row;
		if (leftTop)
			region->Exclude(BRect(rect.left, y, rect.left + cut[row] - 1, y));
		if (rightTop)
			region->Exclude(BRect(rect.right - cut[row] + 1, y, rect.right, y));
		if (!bottom)
			continue;
		y = rect.bottom - row;
		region->Exclude(BRect(rect.left, y, rect.left + cut[row] - 1, y));
		region->Exclude(BRect(rect.right - cut[row] + 1, y, rect.right, y));
	}
}


// Carries the outline of a rectangle round its cut corners.
static void
StrokeCorners(DrawingEngine* engine, const BRect& rect, const int32* cut, int32 rows,
	rgb_color color, bool leftTop, bool rightTop, bool bottom)
{
	for (int32 row = 1; row < rows; row++) {
		float from = cut[row];
		float to = std::max(cut[row], cut[row - 1] - 1);
		float y = rect.top + row;
		if (leftTop)
			engine->StrokeLine(BPoint(rect.left + from, y), BPoint(rect.left + to, y), color);
		if (rightTop)
			engine->StrokeLine(BPoint(rect.right - to, y), BPoint(rect.right - from, y), color);
		if (!bottom)
			continue;
		y = rect.bottom - row;
		engine->StrokeLine(BPoint(rect.left + from, y), BPoint(rect.left + to, y), color);
		engine->StrokeLine(BPoint(rect.right - to, y), BPoint(rect.right - from, y), color);
	}
}


NocturneDecorAddOn::NocturneDecorAddOn(image_id id, const char* name)
	:
	DecorAddOn(id, name)
{
}


Decorator*
NocturneDecorAddOn::_AllocateDecorator(DesktopSettings& settings, BRect rect,
	Desktop* desktop)
{
	return new (std::nothrow)NocturneDecorator(settings, rect, desktop);
}



// Whether the person chose the header bar, in the appearance settings. app_server runs as the
// person, so their settings folder is the one it finds. A missing file or key means the tab.
static bool
ReadHeaderSetting()
{
	BPath path;
	if (find_directory(B_USER_SETTINGS_DIRECTORY, &path) != B_OK
		|| path.Append("Nocturne/appearance") != B_OK)
		return false;

	FILE* file = fopen(path.Path(), "r");
	if (file == NULL)
		return false;

	bool bar = false;
	char line[256];
	while (fgets(line, sizeof(line), file) != NULL) {
		if (strncmp(line, "header=", 7) != 0)
			continue;
		size_t length = strlen(line);
		while (length > 0 && (line[length - 1] == '\n' || line[length - 1] == '\r'))
			line[--length] = '\0';
		bar = Nocturne::IsHeaderBar(line + 7);
	}
	fclose(file);
	return bar;
}


static rgb_color
MixColors(rgb_color from, rgb_color to, float share)
{
	rgb_color color = from;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * share);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * share);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * share);
	return color;
}


static inline uint8
blend_color_value(uint8 a, uint8 b, float position)
{
	int16 delta = (int16)b - a;
	int32 value = a + (int32)(position * delta);
	if (value > 255)
		return 255;
	if (value < 0)
		return 0;

	return (uint8)value;
}


//	#pragma mark -


// TODO: get rid of DesktopSettings here, and introduce private accessor
//	methods to the Decorator base class
NocturneDecorator::NocturneDecorator(DesktopSettings& settings, BRect rect,
	Desktop* desktop)
	:
	TabDecorator(settings, rect, desktop)
{
	fBodyColor = settings.UIColor(B_PANEL_BACKGROUND_COLOR);
	fPrimaryTextColor = settings.UIColor(B_PANEL_TEXT_COLOR);
	fHeaderBar = ReadHeaderSetting();
	fIconTeam = -1;
	fOwnerDesktop = desktop;
	// TODO: If the decorator was created with a frame too small, it should
	// resize itself!

	STRACE(("NocturneDecorator:\n"));
	STRACE(("\tFrame (%.1f,%.1f,%.1f,%.1f)\n",
		rect.left, rect.top, rect.right, rect.bottom));
}


NocturneDecorator::~NocturneDecorator()
{
	STRACE(("NocturneDecorator: ~NocturneDecorator()\n"));
}


// The accent alone is loud as a tab and as the resize wedge, so the focused window takes a good
// part of the palette's cream. The tab, its frame and the wedge all share this color.
static rgb_color
SoftTabColor(rgb_color tabColor)
{
	const float kCreamShare = 0.45f;
	tabColor.red = static_cast<uint8>(tabColor.red * (1 - kCreamShare) + 255 * kCreamShare);
	tabColor.green = static_cast<uint8>(tabColor.green * (1 - kCreamShare) + 255 * kCreamShare);
	tabColor.blue = static_cast<uint8>(tabColor.blue * (1 - kCreamShare) + 240 * kCreamShare);
	return tabColor;
}


static const rgb_color kWhite = {255, 255, 255, 255};
static const rgb_color kBlack = {0, 0, 0, 255};


// #pragma mark - Public methods


/*!	Returns the frame colors for the specified decorator component.

	The meaning of the color array elements depends on the specified component.
	For some components some array elements are unused.

	\param component The component for which to return the frame colors.
	\param highlight The highlight set for the component.
	\param colors An array of colors to be initialized by the function.
*/
void
NocturneDecorator::GetComponentColors(Component component, uint8 highlight,
	ComponentColors _colors, Decorator::Tab* tab)
{
	bool focus = tab != NULL && tab->buttonFocus;
	if (_IsHeader(tab)) {
		_GetHeaderColors(component, highlight, _colors, focus);
		return;
	}
	if (tab != NULL && (_HasButtonsApart(tab) || _HasWideFrame())) {
		_GetWideFrameColors(component, highlight, _colors, focus);
		return;
	}
	rgb_color tabColor = focus ? SoftTabColor(fFocusTabColor) : fNonFocusTabColor;
	rgb_color textColor = focus ? fFocusTextColor : fNonFocusTextColor;
	rgb_color frame = focus ? tabColor : fNonFocusFrameColor;
	rgb_color body = fBodyColor;

	switch (component) {
		case COMPONENT_TAB:
			_colors[COLOR_TAB_FRAME_LIGHT] = tabColor;
			_colors[COLOR_TAB_FRAME_DARK] = tabColor;
			_colors[COLOR_TAB] = tabColor;
			_colors[COLOR_TAB_LIGHT] = tabColor;
			_colors[COLOR_TAB_BEVEL] = tabColor;
			_colors[COLOR_TAB_SHADOW] = tabColor;
			_colors[COLOR_TAB_TEXT] = textColor;
			break;

		case COMPONENT_CLOSE_BUTTON:
		case COMPONENT_ZOOM_BUTTON:
			// The boxes are drawn in the tab's text color, with the tab color inside when
			// pressed.
			_colors[COLOR_BUTTON] = textColor;
			_colors[COLOR_BUTTON_LIGHT] = tabColor;
			break;

		default:
			// Borders: a 1px frame in the frame color, then window body color
			// where Haiku's resize border sits, so the frame looks 1px wide.
			_colors[0] = frame;
			for (int32 i = 1; i < 6; i++)
				_colors[i] = body;
			_colors[6] = tabColor;
			if (highlight == HIGHLIGHT_RESIZE_BORDER) {
				_colors[0] = tabColor;
				_colors[1] = tabColor;
			}
			break;
	}
}


void
NocturneDecorator::UpdateColors(DesktopSettings& settings)
{
	TabDecorator::UpdateColors(settings);
	fBodyColor = settings.UIColor(B_PANEL_BACKGROUND_COLOR);
	fPrimaryTextColor = settings.UIColor(B_PANEL_TEXT_COLOR);
}


// The buttons that stand apart from the tab are outside fTitleBarRect, which is all the base class
// draws above the window.
void
NocturneDecorator::Draw(BRect updateRect)
{
	TabDecorator::Draw(updateRect);
	_DrawButtonsApart(updateRect);
}


void
NocturneDecorator::Draw()
{
	TabDecorator::Draw();
	if (fTopBorder.IsValid())
		_DrawButtonsApart(_ButtonsApartRect());
}


// The base class draws the tab again for this button, which is not where the box is.
void
NocturneDecorator::DrawMinimize(int32 tabIndex)
{
	AutoReadLocker locker(fLocker);

	Decorator::Tab* tab = fTabList.ItemAt(tabIndex);
	if (tab != NULL && _HasButtonsApart(tab)) {
		_DrawMinimize(tab, true, tab->minimizeRect);
		return;
	}

	locker.Unlock();
	TabDecorator::DrawMinimize(tabIndex);
}


// #pragma mark - The tab with its buttons apart


// Titled and document windows, and every stack of them, unless the header bar takes their place.
// Floating windows and the vertical tab have no room beside their tab, so their buttons stay in it.
bool
NocturneDecorator::_HasButtonsApart(const Decorator::Tab* tab) const
{
	return tab != NULL && !_IsHeader(tab)
		&& (tab->look == B_TITLED_WINDOW_LOOK || tab->look == B_DOCUMENT_WINDOW_LOOK);
}


// The frame in the tab's color, as wide as Haiku's resize border. Modal windows have no tab but get
// the same frame, except next to windows with the header bar, where every frame is a thin line.
bool
NocturneDecorator::_HasWideFrame() const
{
	return _HasButtonsApart(fTopTab)
		|| (!fHeaderBar && fTopTab != NULL && fTopTab->look == B_MODAL_WINDOW_LOOK);
}


// The tab runs from a light tint of its color at the top to the color itself at the bottom, which
// is also the frame's. The edge is a darker shade of it. Without focus the same goes for the
// inactive tab color. The boxes have the ground of the inactive tab and the text color as their
// mark, so they can be read on any wallpaper.
void
NocturneDecorator::_GetWideFrameColors(Component component, uint8 highlight,
	ComponentColors _colors, bool focus) const
{
	rgb_color tab = focus ? MixColors(fFocusTabColor, kWhite, 0.2f) : fNonFocusTabColor;
	rgb_color light = MixColors(tab, kWhite, focus ? 0.55f : 0.1f);
	rgb_color edge = focus ? MixColors(tab, kBlack, 0.25f)
		: MixColors(fNonFocusTabColor, fNonFocusTextColor, 0.35f);

	switch (component) {
		case COMPONENT_TAB:
			_colors[COLOR_TAB_FRAME_LIGHT] = edge;
			_colors[COLOR_TAB_FRAME_DARK] = edge;
			_colors[COLOR_TAB] = tab;
			_colors[COLOR_TAB_LIGHT] = light;
			_colors[COLOR_TAB_BEVEL] = light;
			_colors[COLOR_TAB_SHADOW] = edge;
			_colors[COLOR_TAB_TEXT] = focus ? fFocusTextColor : fNonFocusTextColor;
			break;

		case COMPONENT_CLOSE_BUTTON:
		case COMPONENT_ZOOM_BUTTON:
			_colors[COLOR_BUTTON] = focus ? fPrimaryTextColor : fNonFocusTextColor;
			_colors[COLOR_BUTTON_LIGHT] = fNonFocusTabColor;
			break;

		default:
			_colors[0] = edge;
			for (int32 i = 1; i < 7; i++)
				_colors[i] = highlight == HIGHLIGHT_RESIZE_BORDER ? edge : tab;
			break;
	}
}


// The place of the three boxes. The windows of a stack share one set, so it has every button that
// any of them has: it must not change its size when another window comes to the front, because
// app_server does not ask for the footprint again then.
Nocturne::TabButtons
NocturneDecorator::_MakeTabButtons() const
{
	bool closable = false;
	bool zoomable = false;
	bool minimizable = false;
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		uint32 flags = fTabList.ItemAt(i)->flags;
		closable |= (flags & B_NOT_CLOSABLE) == 0;
		zoomable |= (flags & B_NOT_ZOOMABLE) == 0;
		minimizable |= (flags & B_NOT_MINIMIZABLE) == 0;
	}

	const BRect& tabRect = fTabList.ItemAt(0)->tabRect;
	return Nocturne::MakeTabButtons(fLeftBorder.left, fRightBorder.right, tabRect.top,
		tabRect.bottom, Nocturne::HeaderScale(fDrawState.Font().Size()), closable, zoomable,
		minimizable);
}


// The area from the first box to the last, or an invalid rectangle.
BRect
NocturneDecorator::_ButtonsApartRect() const
{
	BRect area;
	if (fTabList.CountItems() == 0 || !_HasButtonsApart(fTopTab))
		return area;

	Nocturne::TabButtons buttons = _MakeTabButtons();
	const BRect* rects[3] = {&buttons.close, &buttons.zoom, &buttons.minimize};
	for (int32 i = 0; i < 3; i++) {
		if (!rects[i]->IsValid())
			continue;
		if (area.IsValid())
			area = area | *rects[i];
		else
			area = *rects[i];
	}
	return area;
}


// Haiku gives a tab the width of its title and two buttons. This one holds the icon and the title,
// and has to end before the boxes, so its width and place are worked out again.
void
NocturneDecorator::_FitTabs()
{
	int32 count = fTabList.CountItems();
	if (count == 0 || !_HasButtonsApart(fTopTab) || !fTabList.ItemAt(0)->tabRect.IsValid())
		return;

	const ServerFont& font = fDrawState.Font();
	float scale = Nocturne::HeaderScale(font.Size());
	float left = fLeftBorder.left;
	float buttonsLeft = _MakeTabButtons().left;
	float room = Nocturne::TabRoom(left, fRightBorder.right, buttonsLeft, scale);
	float least = Nocturne::LeastTabWidth(scale);

	float* widths = new(std::nothrow) float[count];
	if (widths == NULL)
		return;
	for (int32 i = 0; i < count; i++) {
		const char* title = Title(fTabList.ItemAt(i));
		widths[i] = Nocturne::WantedTabWidth(font.StringWidth(title, strlen(title)), scale);
	}
	Nocturne::FitTabWidths(widths, count, room, least);

	float leastWindow = count * least;
	if (buttonsLeft <= fRightBorder.right)
		leastWindow += fRightBorder.right - Nocturne::TabRoom(left, fRightBorder.right, buttonsLeft,
			scale) - left;

	float offset = 0;
	if (count == 1)
		offset = floorf(fTabList.ItemAt(0)->tabLocation * std::max(0.0f, room - widths[0]));
	for (int32 i = 0; i < count; i++) {
		Decorator::Tab* tab = fTabList.ItemAt(i);
		tab->tabRect.left = left + offset;
		tab->tabRect.right = tab->tabRect.left + widths[i];
		tab->tabOffset = static_cast<uint32>(offset);
		tab->minTabSize = leastWindow;
		tab->maxTabSize = widths[i];
		offset += widths[i];
		fTitleBarRect = i == 0 ? tab->tabRect : fTitleBarRect | tab->tabRect;
	}
	fTabsRegion = fTitleBarRect;
	delete[] widths;
}


void
NocturneDecorator::_PlaceButtonsApart(Decorator::Tab* tab)
{
	Nocturne::TabButtons buttons = _MakeTabButtons();
	tab->closeRect = buttons.close;
	tab->zoomRect = buttons.zoom;
	tab->minimizeRect = buttons.minimize;

	const ServerFont& font = fDrawState.Font();
	float scale = Nocturne::HeaderScale(font.Size());
	float room = Nocturne::TabTitleRight(tab->tabRect.right, scale)
		- Nocturne::TabTitleLeft(tab->tabRect.left, scale);
	tab->truncatedTitle = Title(tab);
	// a tab at its least width holds the icon only
	if (room < 2 * font.Size())
		tab->truncatedTitle = "";
	else
		font.TruncateString(&tab->truncatedTitle, B_TRUNCATE_END, room);
	tab->truncatedTitleLength = tab->truncatedTitle.Length();
}


void
NocturneDecorator::_DrawTabWithIcon(Decorator::Tab* tab)
{
	const BRect& tabRect = tab->tabRect;
	ComponentColors colors;
	_GetComponentColors(COMPONENT_TAB, colors, tab);

	// Only the tab of the front window opens into the frame. The others stand behind the frame's
	// edge, which is the last row of their rectangle.
	float bottom = tabRect.bottom;
	if (tab != fTopTab)
		bottom--;

	float height = tabRect.bottom - tabRect.top;
	for (float y = tabRect.top; y <= bottom; y++) {
		fDrawingEngine->StrokeLine(BPoint(tabRect.left, y), BPoint(tabRect.right, y),
			MixColors(colors[COLOR_TAB_LIGHT], colors[COLOR_TAB], (y - tabRect.top) / height));
	}

	rgb_color edge = colors[COLOR_TAB_FRAME_DARK];
	fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.RightTop(), edge);
	fDrawingEngine->StrokeLine(tabRect.LeftTop(), BPoint(tabRect.left, bottom), edge);
	fDrawingEngine->StrokeLine(tabRect.RightTop(), BPoint(tabRect.right, bottom), edge);
	StrokeCorners(fDrawingEngine, tabRect, kTabCut, kTabCutRows, edge, true, true, false);

	float scale = Nocturne::HeaderScale(fDrawState.Font().Size());
	float size = floorf(Nocturne::kTabIconSize * scale);
	float left = tabRect.left + floorf(Nocturne::kTabIconInset * scale);
	float top = floorf((tabRect.top + tabRect.bottom + 2 - size) / 2);
	_DrawAppIcon(_ClientTeam(tab), BRect(left, top, left + size - 1, top + size - 1), colors);
	_DrawTitle(tab, tabRect);
}


void
NocturneDecorator::_DrawWideFrame(const BRect& invalid)
{
	const Component components[] = {COMPONENT_LEFT_BORDER, COMPONENT_RIGHT_BORDER,
		COMPONENT_TOP_BORDER, COMPONENT_BOTTOM_BORDER};
	const BRect* borders[] = {&fLeftBorder, &fRightBorder, &fTopBorder, &fBottomBorder};
	ComponentColors colors;
	for (int32 i = 0; i < 4; i++) {
		if (!invalid.Intersects(*borders[i]))
			continue;
		_GetComponentColors(components[i], colors, fTopTab);
		fDrawingEngine->FillRect(*borders[i], colors[1]);
	}

	// a fine line along the outside and along the window's content
	_GetComponentColors(COMPONENT_TOP_BORDER, colors, fTopTab);
	fDrawingEngine->StrokeRect(fBorderRect, colors[0]);
	fDrawingEngine->StrokeRect(fFrame.InsetByCopy(-1, -1), colors[0]);
	StrokeCorners(fDrawingEngine, fBorderRect, kSmallCut, kSmallCutRows, colors[0],
		!_TabCoversCorner(false), !_TabCoversCorner(true), true);
}


// The knob of a document window: a triangle in the corner of the content, on the window's body. It
// fills the square that Haiku takes out of the content for it.
void
NocturneDecorator::_DrawKnobInFrame()
{
	float leg = floorf(fResizeKnobSize - fBorderWidth);
	fDrawingEngine->FillRect(BRect(fFrame.right - leg, fFrame.bottom - leg, fFrame.right,
		fFrame.bottom), fBodyColor);

	rgb_color color = _ResizeWedgeColor(IsFocus(fTopTab));
	for (int32 reach = 0; reach < leg; reach++) {
		float y = fFrame.bottom - reach;
		fDrawingEngine->StrokeLine(BPoint(fFrame.right - (leg - 1 - reach), y),
			BPoint(fFrame.right, y), color);
	}
}


// Where a tab stands on a top corner of the frame, the corner stays square.
bool
NocturneDecorator::_TabCoversCorner(bool right) const
{
	if (!fTitleBarRect.IsValid())
		return false;
	if (right)
		return fTitleBarRect.right > fBorderRect.right - kSmallCut[0];
	return fTitleBarRect.left < fBorderRect.left + kSmallCut[0];
}


void
NocturneDecorator::_DrawButtonsApart(const BRect& invalid)
{
	if (!_HasButtonsApart(fTopTab) || !invalid.Intersects(_ButtonsApartRect()))
		return;

	if (invalid.Intersects(fTopTab->closeRect))
		_DrawClose(fTopTab, false, fTopTab->closeRect);
	if (invalid.Intersects(fTopTab->zoomRect))
		_DrawZoom(fTopTab, false, fTopTab->zoomRect);
	if (invalid.Intersects(fTopTab->minimizeRect))
		_DrawMinimize(fTopTab, false, fTopTab->minimizeRect);
}


// One box: an outlined ground with a fine mark in the middle. A button the front window of a stack
// does not have keeps its box, with a faint mark.
void
NocturneDecorator::_DrawApartGlyph(DrawingEngine* engine, const BRect& rect, bool down,
	const ComponentColors& colors, Glyph glyph)
{
	rgb_color color = colors[COLOR_BUTTON];
	rgb_color ground = colors[COLOR_BUTTON_LIGHT];
	rgb_color line = MixColors(ground, color, 0.3f);
	if (down)
		ground = MixColors(ground, color, 0.2f);
	engine->FillRect(rect, ground);
	engine->StrokeRect(rect, line);
	StrokeCorners(engine, rect, kSmallCut, kSmallCutRows, line, true, true, true);

	// an even box height needs an even mark to have it in the middle
	float side = floorf((rect.Height() + 1) / 4) * 2;
	float left = floorf(rect.left + (rect.Width() + 1 - side) / 2);
	float top = floorf(rect.top + (rect.Height() + 1 - side) / 2);
	BRect mark(left, top, left + side - 1, top + side - 1);
	switch (glyph) {
		case GLYPH_CLOSE:
			for (int32 shift = 0; shift < 2; shift++) {
				engine->StrokeLine(BPoint(mark.left + shift, mark.top),
					BPoint(mark.right, mark.bottom - shift), color);
				engine->StrokeLine(BPoint(mark.right - shift, mark.top),
					BPoint(mark.left, mark.bottom - shift), color);
			}
			break;

		case GLYPH_ZOOM:
			engine->StrokeRect(mark, color);
			break;

		case GLYPH_MINIMIZE:
			engine->FillRect(BRect(mark.left, top + side / 2, mark.right, top + side / 2), color);
			break;
	}
}


// #pragma mark - The header bar


// The bar replaces the tab of a window that has one title and a regular titled or document look.
// Stacked windows, floating windows and the vertical tab keep the tab.
bool
NocturneDecorator::_IsHeader(const Decorator::Tab* tab) const
{
	return fHeaderBar && tab != NULL && fTabList.CountItems() == 1
		&& (tab->look == B_TITLED_WINDOW_LOOK || tab->look == B_DOCUMENT_WINDOW_LOOK);
}


// Haiku makes a button's bitmap one pixel smaller than its rectangle in each direction, which is a
// part of the look of the buttons in a tab. The header's buttons and the boxes beside a tab fill
// their rectangles, so a pressed or filled one reaches the edge it is meant to.
int32
NocturneDecorator::_ButtonExtra(const Decorator::Tab* tab) const
{
	return _GetButtonStyle(tab) == BUTTON_IN_TAB ? 0 : 1;
}


NocturneDecorator::ButtonStyle
NocturneDecorator::_GetButtonStyle(const Decorator::Tab* tab) const
{
	if (_IsHeader(tab))
		return BUTTON_IN_BAR;
	return _HasButtonsApart(tab) ? BUTTON_APART : BUTTON_IN_TAB;
}


// The bar is the inactive tab color, the same as the window's other raised parts. When the window
// has no focus it steps halfway back to the window body.
rgb_color
NocturneDecorator::_HeaderBarColor(bool focus) const
{
	return focus ? fNonFocusTabColor : MixColors(fBodyColor, fNonFocusTabColor, 0.5f);
}


// The header's colors. The outline is the accent while the window has the focus and the quiet
// frame color otherwise. Close is the one filled button: the accent with the ink of the tab as its
// mark.
void
NocturneDecorator::_GetHeaderColors(Component component, uint8 highlight, ComponentColors _colors,
	bool focus) const
{
	rgb_color outline = focus ? fFocusTabColor : fNonFocusFrameColor;
	rgb_color bar = _HeaderBarColor(focus);
	rgb_color text = focus ? fPrimaryTextColor : fNonFocusTextColor;

	switch (component) {
		case COMPONENT_TAB:
			_colors[COLOR_TAB_FRAME_LIGHT] = outline;
			_colors[COLOR_TAB_FRAME_DARK] = outline;
			_colors[COLOR_TAB] = bar;
			_colors[COLOR_TAB_LIGHT] = bar;
			_colors[COLOR_TAB_BEVEL] = bar;
			_colors[COLOR_TAB_SHADOW] = bar;
			_colors[COLOR_TAB_TEXT] = text;
			break;

		case COMPONENT_CLOSE_BUTTON:
			_colors[COLOR_BUTTON] = focus ? fFocusTextColor : fNonFocusTextColor;
			_colors[COLOR_BUTTON_LIGHT] = focus ? fFocusTabColor : bar;
			break;

		case COMPONENT_ZOOM_BUTTON:
			_colors[COLOR_BUTTON] = text;
			_colors[COLOR_BUTTON_LIGHT] = bar;
			break;

		default:
			// a 1px outline, then the window body where Haiku's resize border sits
			_colors[0] = outline;
			for (int32 i = 1; i < 6; i++)
				_colors[i] = fBodyColor;
			_colors[6] = outline;
			if (highlight == HIGHLIGHT_RESIZE_BORDER) {
				_colors[0] = outline;
				_colors[1] = outline;
			}
			break;
	}
}


// The bar is a flat fill with a 1px outline on all four sides. The left and right outline carry on
// down the window as its frame, the bottom one is the line between the bar and the window.
void
NocturneDecorator::_DrawHeaderBar(Decorator::Tab* tab, BRect invalid)
{
	const BRect& tabRect = tab->tabRect;

	ComponentColors colors;
	_GetComponentColors(COMPONENT_TAB, colors, tab);

	// Soft sheen: the fill gets lighter toward the top edge and darker toward the bottom, one
	// row at a time, so the bar reads as a lacquered surface. The shares follow the concept page.
	int32 top = static_cast<int32>(tabRect.top);
	int32 bottom = static_cast<int32>(tabRect.bottom);
	float height = bottom - top;
	for (int32 y = top; y <= bottom; y++) {
		float position = height > 0 ? (y - top) / height : 0;
		rgb_color row = colors[COLOR_TAB];
		if (position < 0.55f)
			row = MixColors(row, kWhite, 0.10f * (1 - position / 0.55f));
		else
			row = MixColors(row, kBlack, 0.12f * (position - 0.55f) / 0.45f);
		fDrawingEngine->StrokeLine(BPoint(tabRect.left, y), BPoint(tabRect.right, y), row);
	}
	rgb_color outline = colors[COLOR_TAB_FRAME_DARK];
	fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.RightTop(), outline);
	fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.LeftBottom(), outline);
	fDrawingEngine->StrokeLine(tabRect.RightTop(), tabRect.RightBottom(), outline);
	fDrawingEngine->StrokeLine(tabRect.LeftBottom(), tabRect.RightBottom(), outline);

	_DrawHeaderIcon(tab);
	_DrawTitle(tab, tabRect);
	_DrawButtons(tab, invalid);
}


// The app's icon at the left of the bar. The decorator is not told which app the window belongs to, so
// the first time it needs the icon it looks for the window that has this decorator, in the desktop's
// list, and takes the team from that window. An app without an icon gets a plain square.
void
NocturneDecorator::_DrawHeaderIcon(Decorator::Tab* tab)
{
	if (fIconTeam == -1)
		_FindClientTeam();

	float scale = Nocturne::HeaderScale(fDrawState.Font().Size());
	Nocturne::HeaderLayout layout = Nocturne::MakeHeaderLayout(tab->tabRect, scale,
		(tab->flags & B_NOT_CLOSABLE) == 0, (tab->flags & B_NOT_ZOOMABLE) == 0,
		(tab->flags & B_NOT_MINIMIZABLE) == 0);
	float top = floorf((tab->tabRect.top + tab->tabRect.bottom + 1 - layout.iconSize) / 2);
	BRect target(layout.iconLeft, top, layout.iconLeft + layout.iconSize - 1,
		top + layout.iconSize - 1);

	ComponentColors colors;
	_GetComponentColors(COMPONENT_TAB, colors, tab);
	_DrawAppIcon(fIconTeam, target, colors);
}


void
NocturneDecorator::_DrawAppIcon(team_id team, const BRect& target, const ComponentColors& colors)
{
	ServerBitmap* icon = NULL;
	if (team > 0)
		icon = AppIconCache::IconForTeam(team, target.IntegerWidth() + 1);
	if (icon == NULL) {
		fDrawingEngine->StrokeRect(target.InsetByCopy(1, 1),
			MixColors(colors[COLOR_TAB], colors[COLOR_TAB_TEXT], 0.5f));
		return;
	}

	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_ALPHA, oldMode);
	fDrawingEngine->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	fDrawingEngine->DrawBitmap(icon, icon->Bounds(), target);
	fDrawingEngine->SetBlendingMode(B_CONSTANT_ALPHA, B_ALPHA_OVERLAY);
	fDrawingEngine->SetDrawingMode(oldMode);
}


// A decorator draws with the desktop already locked by the caller, so the window list can be read
// as it is. Locking the desktop again here deadlocks as soon as another thread waits for the write
// lock, because Haiku's lock lets no new reader in once a writer is waiting.
void
NocturneDecorator::_FindClientTeam()
{
	// 0 stays when no window is found, so the search is not repeated at every redraw
	fIconTeam = 0;
	for (Window* window = fOwnerDesktop->AllWindows().FirstWindow(); window != NULL;
			window = window->NextWindow(kAllWindowList)) {
		if (window->Decorator() == this && window->ServerWindow() != NULL) {
			fIconTeam = window->ServerWindow()->ClientTeam();
			break;
		}
	}
}


// The team of one window of a stack. All of them share this decorator, in the order of the tabs.
// The tabs change places and windows, so nothing is kept. See _FindClientTeam() about the lock.
team_id
NocturneDecorator::_ClientTeam(const Decorator::Tab* tab) const
{
	int32 index = -1;
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		if (fTabList.ItemAt(i) == tab)
			index = i;
	}

	for (Window* window = fOwnerDesktop->AllWindows().FirstWindow(); window != NULL;
			window = window->NextWindow(kAllWindowList)) {
		if (window->Decorator() == this && window->ServerWindow() != NULL
			&& (fTabList.CountItems() == 1 || window->PositionInStack() == index))
			return window->ServerWindow()->ClientTeam();
	}
	return -1;
}


// The marks of the header's buttons: a two pixel cross, a short line low in the box and a solid
// triangle in the lower right corner. Pressed, a button's ground gets lighter.
void
NocturneDecorator::_DrawHeaderGlyph(DrawingEngine* engine, const BRect rect, bool down,
	const ComponentColors& colors, Glyph glyph)
{
	rgb_color background = colors[COLOR_BUTTON_LIGHT];
	rgb_color color = colors[COLOR_BUTTON];
	if (down) {
		background = glyph == GLYPH_CLOSE ? tint_color(background, B_LIGHTEN_1_TINT)
			: MixColors(background, color, 0.2f);
	}
	engine->FillRect(rect, background);

	float side = floorf(std::min(rect.Width(), rect.Height()) / 3);
	float left = floorf(rect.left + (rect.Width() + 1 - side) / 2);
	float top = floorf(rect.top + (rect.Height() + 1 - side) / 2);

	switch (glyph) {
		case GLYPH_CLOSE:
			for (int32 shift = 0; shift < 2; shift++) {
				engine->StrokeLine(BPoint(left + shift, top),
					BPoint(left + shift + side - 2, top + side - 2), color);
				engine->StrokeLine(BPoint(left + shift + side - 2, top),
					BPoint(left + shift, top + side - 2), color);
			}
			break;

		case GLYPH_ZOOM:
			for (int32 row = 0; row < static_cast<int32>(side); row++) {
				engine->StrokeLine(BPoint(left + side - 1 - row, top + row),
					BPoint(left + side - 1, top + row), color);
			}
			break;

		case GLYPH_MINIMIZE:
			engine->FillRect(BRect(left, top + side - 2, left + side - 1, top + side - 1), color);
			break;
	}
}


// #pragma mark - Protected methods


// The strip with the three buttons is a little darker than the title's part of the tab, which
// is what makes the title look like a tab of its own.
static rgb_color
StripColor(rgb_color tabColor)
{
	tabColor.red = static_cast<uint8>(tabColor.red * 0.84f);
	tabColor.green = static_cast<uint8>(tabColor.green * 0.84f);
	tabColor.blue = static_cast<uint8>(tabColor.blue * 0.84f);
	return tabColor;
}


// The wedge in the bottom right corner is the accent while the window has the focus, and just a
// little lighter than the frame when it has not, so it is there to be found but does not shout.
rgb_color
NocturneDecorator::_ResizeWedgeColor(bool focus) const
{
	if (_HasWideFrame()) {
		ComponentColors colors;
		_GetWideFrameColors(COMPONENT_BOTTOM_BORDER, HIGHLIGHT_NONE, colors, focus);
		return colors[1];
	}
	if (focus)
		return _IsHeader(fTopTab) ? fFocusTabColor : SoftTabColor(fFocusTabColor);
	return MixColors(fNonFocusFrameColor, fNonFocusTextColor, 0.35f);
}


// The top corners of every tab are rounded: the pixels of the corner are taken out of the
// window's footprint, so the desktop shows through them. The same goes for the corners of the wide
// frame and of the boxes beside the tab.
void
NocturneDecorator::_GetFootprint(BRegion* region)
{
	TabDecorator::_GetFootprint(region);

	float leg = _ResizeTriangleLeg();
	for (int32 reach = 0; reach <= leg; reach++) {
		float y = fBottomBorder.bottom - reach;
		region->Include(BRect(fBottomBorder.right - (leg - reach), y, fBottomBorder.right, y));
	}

	for (int32 index = 0; index < fTabList.CountItems(); index++) {
		const BRect& tabRect = fTabList.ItemAt(index)->tabRect;
		if (!tabRect.IsValid() || fTabList.ItemAt(index)->look == kLeftTitledWindowLook
			|| _IsHeader(fTabList.ItemAt(index)))
			continue;
		CutCorners(region, tabRect, kTabCut, kTabCutRows, true, true, false);
	}

	if (_HasWideFrame()) {
		CutCorners(region, fBorderRect, kSmallCut, kSmallCutRows, !_TabCoversCorner(false),
			!_TabCoversCorner(true), true);
	}

	if (!_HasButtonsApart(fTopTab))
		return;
	Nocturne::TabButtons buttons = _MakeTabButtons();
	const BRect* rects[3] = {&buttons.close, &buttons.zoom, &buttons.minimize};
	for (int32 i = 0; i < 3; i++) {
		if (!rects[i]->IsValid())
			continue;
		region->Include(*rects[i]);
		CutCorners(region, *rects[i], kSmallCut, kSmallCutRows, true, true, true);
	}
}


void
NocturneDecorator::_DrawFrame(BRect rect)
{
	STRACE(("_DrawFrame(%f,%f,%f,%f)\n", rect.left, rect.top,
		rect.right, rect.bottom));

	// NOTE: the DrawingEngine needs to be locked for the entire
	// time for the clipping to stay valid for this decorator

	if (fTopTab->look == B_NO_BORDER_WINDOW_LOOK)
		return;

	if (fBorderWidth <= 0)
		return;

	// Draw the border frame
	BRect r = BRect(fTopBorder.LeftTop(), fBottomBorder.RightBottom());
	bool wideFrame = _HasWideFrame();
	if (wideFrame)
		_DrawWideFrame(rect);
	switch (wideFrame ? B_NO_BORDER_WINDOW_LOOK : (int)fTopTab->look) {
		case B_TITLED_WINDOW_LOOK:
		case B_DOCUMENT_WINDOW_LOOK:
		case B_MODAL_WINDOW_LOOK:
		{
			// left
			if (rect.Intersects(fLeftBorder.InsetByCopy(0, -fBorderWidth))) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_LEFT_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 5; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + i, r.top + i),
						BPoint(r.left + i, r.bottom - i), colors[i]);
				}
				// redraw line to be part of tab title
				fDrawingEngine->StrokeLine(BPoint(r.left, r.top),
					BPoint(r.left, r.top + 4), colors[6]);
				
			}
			// bottom
			if (rect.Intersects(fBottomBorder)) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_BOTTOM_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 5; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + i, r.bottom - i),
						BPoint(r.right - i, r.bottom - i),
						colors[i]);
				}
			}
			// right
			if (rect.Intersects(fRightBorder.InsetByCopy(0, -fBorderWidth))) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_RIGHT_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 5; i++) {
						fDrawingEngine->StrokeLine(BPoint(r.right - i, r.top + i),
							BPoint(r.right - i, r.bottom - i),
							colors[i]);
				}
				// redraw line to be part of tab title
				fDrawingEngine->StrokeLine(BPoint(r.right, r.top),
					BPoint(r.right, r.top + 4),
					colors[6]);
			}
			// top
			if (rect.Intersects(fTopBorder)) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_TOP_BORDER, colors, fTopTab);

				// under the bar the border is plain window body, with no tint
				bool header = _IsHeader(fTopTab);
				for (int8 i = 0; header && i < 5; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + 1, r.top + i),
						BPoint(r.right - 1, r.top + i), colors[i]);
				}
				for (int8 i = 0; !header && i < 5; i++) {
					if (i<4)
					{
						fDrawingEngine->StrokeLine(BPoint(r.left + 1, r.top + i),
							BPoint(r.right - 1, r.top + i), tint_color(colors[i], (i*0.01+1)));
					}
					else
					{
						fDrawingEngine->StrokeLine(BPoint(r.left + 1, r.top + i),
							BPoint(r.right - 1, r.top + i), tint_color(colors[3], 1.1));
					}
				}
			}
			break;
		}

		case B_FLOATING_WINDOW_LOOK:
		case kLeftTitledWindowLook:
		{
			// top
			if (rect.Intersects(fTopBorder)) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_TOP_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 3; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + i, r.top + i),
						BPoint(r.right - i, r.top + i), tint_color(colors[1], 0.95));
				}
				if (fTitleBarRect.IsValid() && fTopTab->look != kLeftTitledWindowLook) {
					// grey along the bottom of the tab
					// (overwrites "white" from frame)
					fDrawingEngine->StrokeLine(
						BPoint(fTitleBarRect.left + 2,
							fTitleBarRect.bottom + 1),
						BPoint(fTitleBarRect.right - 2,
							fTitleBarRect.bottom + 1), colors[2]);
				}
			}
			// left
			if (rect.Intersects(fLeftBorder.InsetByCopy(0, -fBorderWidth))) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_LEFT_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 3; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + i, r.top + i),
						BPoint(r.left + i, r.bottom - i), colors[i * 2]);
				}
				if (fTopTab->look == kLeftTitledWindowLook
					&& fTitleBarRect.IsValid()) {
					// grey along the right side of the tab
					// (overwrites "white" from frame)
					fDrawingEngine->StrokeLine(
						BPoint(fTitleBarRect.right + 1,
							fTitleBarRect.top + 2),
						BPoint(fTitleBarRect.right + 1,
							fTitleBarRect.bottom - 2), colors[2]);
				}
			}
			// bottom
			if (rect.Intersects(fBottomBorder)) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_BOTTOM_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 3; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.left + i, r.bottom - i),
						BPoint(r.right - i, r.bottom - i),
						colors[(2 - i) == 2 ? 5 : (2 - i) * 2]);
				}
			}
			// right
			if (rect.Intersects(fRightBorder.InsetByCopy(0, -fBorderWidth))) {
				ComponentColors colors;
				_GetComponentColors(COMPONENT_RIGHT_BORDER, colors, fTopTab);

				for (int8 i = 0; i < 3; i++) {
					fDrawingEngine->StrokeLine(BPoint(r.right - i, r.top + i),
						BPoint(r.right - i, r.bottom - i),
						colors[(2 - i) == 2 ? 5 : (2 - i) * 2]);
				}
			}
			break;
		}

		case B_BORDERED_WINDOW_LOOK:
		{
			// TODO: Draw the borders individually!
			ComponentColors colors;
			_GetComponentColors(COMPONENT_LEFT_BORDER, colors, fTopTab);

			fDrawingEngine->StrokeRect(r, colors[5]);
			break;
		}

		default:
			// don't draw a border frame
			break;
	}

	// Draw the resize knob if we're supposed to
	if (!(fTopTab->flags & B_NOT_RESIZABLE)) {
		r = fResizeRect;

		ComponentColors colors;
		_GetComponentColors(COMPONENT_RESIZE_CORNER, colors, fTopTab);

		switch ((int)fTopTab->look) {
			case B_DOCUMENT_WINDOW_LOOK:
			{
				if (!rect.Intersects(r))
					break;

				if (wideFrame) {
					_DrawKnobInFrame();
					break;
				}

				float x = r.right - 3;
				float y = r.bottom - 3;

				BRect bg(x - 15, y - 15, x, y);

				BGradientLinear gradient;
				gradient.SetStart(bg.LeftTop());
				gradient.SetEnd(bg.RightBottom());
				gradient.AddColor(tint_color(colors[1], 1.05), 0);
				gradient.AddColor(tint_color(colors[1], 1.0), 255);

				fDrawingEngine->FillRect(bg, gradient);

				fDrawingEngine->StrokeLine(BPoint(x - 15, y - 15),
					BPoint(x - 15, y - 1), colors[4]);
				fDrawingEngine->StrokeLine(BPoint(x - 15, y - 15),
					BPoint(x - 1, y - 15), colors[4]);

				// A solid triangle in the corner is an easy target to grab.
				// It turns gold while the window has the focus.
				rgb_color tip = _ResizeWedgeColor(IsFocus(fTopTab));
				for (int32 i = 0; i <= 14; i++) {
					fDrawingEngine->StrokeLine(BPoint(x - 14 + i, y - i), BPoint(x, y - i),
						tip);
				}
				break;
			}

			case B_TITLED_WINDOW_LOOK:
			case B_FLOATING_WINDOW_LOOK:
			case B_MODAL_WINDOW_LOOK:
			case kLeftTitledWindowLook:
			{
				if (!rect.Intersects(ResizeCorner(fBottomBorder)))
					break;

				// The wedge is the pointer's target as well: see _ResizeTriangleLeg().
				rgb_color tip = _ResizeWedgeColor(IsFocus(fTopTab));
				float leg = _ResizeTriangleLeg();
				// a wide frame has an edge of its own, which goes on around the corner
				int32 edge = wideFrame ? 1 : 0;
				for (int32 reach = edge; reach <= leg - edge; reach++) {
					float y = fBottomBorder.bottom - reach;
					fDrawingEngine->StrokeLine(BPoint(fBottomBorder.right - (leg - reach), y),
						BPoint(fBottomBorder.right - edge, y), tip);
				}
				if (wideFrame) {
					ComponentColors edgeColors;
					_GetComponentColors(COMPONENT_BOTTOM_BORDER, edgeColors, fTopTab);
					StrokeCorners(fDrawingEngine, fBorderRect, kSmallCut, kSmallCutRows,
						edgeColors[0], false, false, true);
				}

				break;
			}

			default:
				// don't draw resize corner
				break;
		}
	}
}


/*!	\brief Actually draws the tab

	This function is called when the tab itself needs drawn. Other items,
	like the window title or buttons, should not be drawn here.

	\param tab The \a tab to update.
	\param rect The area of the \a tab to update.
*/
void
NocturneDecorator::_DrawTab(Decorator::Tab* tab, BRect invalid)
{
	STRACE(("_DrawTab(%.1f,%.1f,%.1f,%.1f)\n",
		invalid.left, invalid.top, invalid.right, invalid.bottom));
	const BRect& tabRect = tab->tabRect;
	// If a window has a tab, this will draw it and any buttons which are
	// in it.
	if (!tabRect.IsValid() || !invalid.Intersects(tabRect))
		return;

	if (_IsHeader(tab)) {
		_DrawHeaderBar(tab, invalid);
		return;
	}

	if (_HasButtonsApart(tab)) {
		_DrawTabWithIcon(tab);
		return;
	}

	ComponentColors colors;
	_GetComponentColors(COMPONENT_TAB, colors, tab);

	if (tab && tab->buttonFocus) {
		// outer frame
		fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.LeftBottom(),
			colors[COLOR_TAB_FRAME_DARK]);
		fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.RightTop(),
			colors[COLOR_TAB_FRAME_DARK]);
		if (tab->look != kLeftTitledWindowLook) {
			fDrawingEngine->StrokeLine(tabRect.RightTop(), tabRect.RightBottom(),
				colors[COLOR_TAB_FRAME_DARK]);
		} else {
			fDrawingEngine->StrokeLine(tabRect.LeftBottom(),
				tabRect.RightBottom(), fFocusFrameColor);
		}
	} else {
		// outer frame
		fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.LeftBottom(),
			colors[COLOR_TAB_FRAME_DARK]);
		fDrawingEngine->StrokeLine(tabRect.LeftTop(), tabRect.RightTop(),
			colors[COLOR_TAB_FRAME_DARK]);
		if (tab->look != kLeftTitledWindowLook) {
			fDrawingEngine->StrokeLine(tabRect.RightTop(), tabRect.RightBottom(),
				colors[COLOR_TAB_FRAME_DARK]);
		} else {
			fDrawingEngine->StrokeLine(tabRect.LeftBottom(),
				tabRect.RightBottom(), fFocusFrameColor);
		}
	}

	float tabBotton = tabRect.bottom;
	if (fTopTab != tab)
		tabBotton -= 1;

	// flat fill, no bevel and no gradient. The strip with the buttons is darker, and the title
	// part has a corner of its own, so it reads as a tab sitting on the strip.
	if (tab->look != kLeftTitledWindowLook) {
		BRect fill(tabRect.left + 1, tabRect.top + 1, tabRect.right - 1, tabBotton);
		float buttonsRight = tabRect.left;
		if (tab->closeRect.IsValid())
			buttonsRight = tab->closeRect.right;
		if (tab->zoomRect.IsValid() && tab->zoomRect.left > tabRect.left
			&& tab->zoomRect.right > buttonsRight)
			buttonsRight = tab->zoomRect.right;
		if (tab->minimizeRect.IsValid() && tab->minimizeRect.right > buttonsRight)
			buttonsRight = tab->minimizeRect.right;

		if (buttonsRight > tabRect.left) {
			float separator = floorf(buttonsRight + tab->textOffset / 2);
			fDrawingEngine->FillRect(fill, StripColor(colors[COLOR_TAB]));
			// the title part, rounded at its top left
			static const int32 kTitleCut[] = {3, 1, 1};
			rgb_color line = colors[COLOR_TAB];
			line.red = static_cast<uint8>((line.red + colors[COLOR_TAB_TEXT].red) / 2);
			line.green = static_cast<uint8>((line.green + colors[COLOR_TAB_TEXT].green) / 2);
			line.blue = static_cast<uint8>((line.blue + colors[COLOR_TAB_TEXT].blue) / 2);
			for (int32 row = 0; row < 3; row++) {
				fDrawingEngine->FillRect(BRect(separator + kTitleCut[row], fill.top + row,
					fill.right, fill.top + row), colors[COLOR_TAB]);
				fDrawingEngine->FillRect(BRect(separator + kTitleCut[row] - 1, fill.top + row,
					separator + kTitleCut[row] - 1, fill.top + row), line);
			}
			// the left edge of the title part runs straight down and flares out to the left at
			// the bottom, like the foot of a tab
			static const int32 kFoot[] = {0, 0, 1, 2};
			fDrawingEngine->FillRect(BRect(separator, fill.top + 3, fill.right, tabBotton),
				colors[COLOR_TAB]);
			fDrawingEngine->StrokeLine(BPoint(separator, fill.top + 3),
				BPoint(separator, tabBotton - 4), line);
			for (int32 row = 0; row < 4; row++) {
				float y = tabBotton - 3 + row;
				float edge = separator - kFoot[row];
				if (kFoot[row] > 0) {
					fDrawingEngine->FillRect(BRect(edge, y, separator - 1, y), colors[COLOR_TAB]);
					fDrawingEngine->FillRect(BRect(edge, y, edge, y), line);
				} else
					fDrawingEngine->FillRect(BRect(edge, y, edge, y), line);
			}
		} else
			fDrawingEngine->FillRect(fill, colors[COLOR_TAB]);
	} else {
		fDrawingEngine->FillRect(BRect(tabRect.left + 1, tabRect.top + 1,
			tabRect.right, tabRect.bottom - 1), colors[COLOR_TAB]);
	}

	_DrawTitle(tab, tabRect);

	_DrawButtons(tab, invalid);
}


/*!	\brief Actually draws the title

	The main tasks for this function are to ensure that the decorator draws
	the title only in its own area and drawing the title itself.
	Using B_OP_COPY for drawing the title is recommended because of the marked
	performance hit of the other drawing modes, but it is not a requirement.

	\param tab The \a tab to update.
	\param rect area of the title to update.
*/
void
NocturneDecorator::_DrawTitle(Decorator::Tab* _tab, BRect rect)
{
	STRACE(("_DrawTitle(%f,%f,%f,%f)\n", rect.left, rect.top, rect.right,
		rect.bottom));

	Decorator::Tab* tab = static_cast<Decorator::Tab*>(_tab);

	const BRect& tabRect = tab->tabRect;
	const BRect& closeRect = tab->closeRect;
	const BRect& zoomRect = tab->zoomRect;

	ComponentColors colors;
	_GetComponentColors(COMPONENT_TAB, colors, tab);

	fDrawingEngine->SetDrawingMode(B_OP_OVER);
	fDrawingEngine->SetHighColor(colors[COLOR_TAB_TEXT]);
	fDrawingEngine->SetFont(fDrawState.Font());

	// figure out position of text
	font_height fontHeight;
	fDrawState.Font().GetHeight(fontHeight);

	BPoint titlePos;
	if (_IsHeader(tab)) {
		Nocturne::HeaderLayout layout = Nocturne::MakeHeaderLayout(tabRect,
			Nocturne::HeaderScale(fDrawState.Font().Size()), (tab->flags & B_NOT_CLOSABLE) == 0,
			(tab->flags & B_NOT_ZOOMABLE) == 0, (tab->flags & B_NOT_MINIMIZABLE) == 0);
		titlePos.x = layout.titleLeft;
		titlePos.y = floorf((tabRect.top + tabRect.bottom + fontHeight.ascent
			- fontHeight.descent) / 2.0 + 0.5);
	} else if (_HasButtonsApart(tab)) {
		titlePos.x = Nocturne::TabTitleLeft(tabRect.left,
			Nocturne::HeaderScale(fDrawState.Font().Size()));
		titlePos.y = floorf((tabRect.top + tabRect.bottom + 1 + fontHeight.ascent
			- fontHeight.descent) / 2.0 + 0.5);
	} else if (tab->look != kLeftTitledWindowLook) {
		// after the last button, which are both on the left
		float buttonsRight = tabRect.left;
		if (closeRect.IsValid())
			buttonsRight = closeRect.right;
		if (zoomRect.IsValid() && zoomRect.right > buttonsRight && zoomRect.left > tabRect.left)
			buttonsRight = zoomRect.right;
		if (tab->minimizeRect.IsValid() && tab->minimizeRect.right > buttonsRight)
			buttonsRight = tab->minimizeRect.right;
		titlePos.x = buttonsRight + tab->textOffset;
		titlePos.y = floorf(((tabRect.top + 2.0) + tabRect.bottom
			+ fontHeight.ascent + fontHeight.descent) / 2.0
			- fontHeight.descent + 0.5);
	} else {
		titlePos.x = floorf(((tabRect.left + 2.0) + tabRect.right
			+ fontHeight.ascent + fontHeight.descent) / 2.0
			- fontHeight.descent + 0.5);
		titlePos.y = zoomRect.IsValid() ? zoomRect.top - tab->textOffset
			: tabRect.bottom - tab->textOffset;
	}

	fDrawingEngine->DrawString(tab->truncatedTitle, tab->truncatedTitleLength,
		titlePos);

	fDrawingEngine->SetDrawingMode(B_OP_COPY);
}


/*!	\brief Actually draws the close button

	Unless a subclass has a particularly large button, it is probably
	unnecessary to check the update rectangle.

	\param _tab The \a tab to update.
	\param direct Draw without double buffering.
	\param rect The area of the button to update.
*/
void
NocturneDecorator::_DrawClose(Decorator::Tab* _tab, bool direct, BRect rect)
{
	STRACE(("_DrawClose(%f,%f,%f,%f)\n", rect.left, rect.top, rect.right,
		rect.bottom));

	Decorator::Tab* tab = static_cast<Decorator::Tab*>(_tab);

	if (_HasButtonsApart(tab) && (tab != fTopTab || !rect.IsValid()
			|| (tab->flags & B_NOT_CLOSABLE) != 0)) {
		_DrawUnusedButton(tab, rect, GLYPH_CLOSE);
		return;
	}

	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->closePressed ? 0 : 2);
	ServerBitmap* bitmap = tab->closeBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_CLOSE,
			tab->closePressed, rect.IntegerWidth() + _ButtonExtra(tab),
			rect.IntegerHeight() + _ButtonExtra(tab));
		tab->closeBitmaps[index] = bitmap;
	}

	_DrawButtonBitmap(bitmap, direct, rect);
}


/*!	\brief Actually draws the zoom button

	Unless a subclass has a particularly large button, it is probably
	unnecessary to check the update rectangle.

	\param _tab The \a tab to update.
	\param direct Draw without double buffering.
	\param rect The area of the button to update.
*/
void
NocturneDecorator::_DrawZoom(Decorator::Tab* _tab, bool direct, BRect rect)
{
	STRACE(("_DrawZoom(%f,%f,%f,%f)\n", rect.left, rect.top, rect.right,
		rect.bottom));

	if (rect.IntegerWidth() < 1)
		return;

	Decorator::Tab* tab = static_cast<Decorator::Tab*>(_tab);
	if (_HasButtonsApart(tab) && (tab != fTopTab || !rect.IsValid()
			|| (tab->flags & B_NOT_ZOOMABLE) != 0)) {
		_DrawUnusedButton(tab, rect, GLYPH_ZOOM);
		return;
	}

	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->zoomPressed ? 0 : 2);
	ServerBitmap* bitmap = tab->zoomBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_ZOOM,
			tab->zoomPressed, rect.IntegerWidth() + _ButtonExtra(tab),
			rect.IntegerHeight() + _ButtonExtra(tab));
		tab->zoomBitmaps[index] = bitmap;
	}

	_DrawButtonBitmap(bitmap, direct, rect);
}


void
NocturneDecorator::_DrawMinimize(Decorator::Tab* _tab, bool direct, BRect rect)
{
	if (rect.IntegerWidth() < 1)
		return;

	Decorator::Tab* tab = static_cast<Decorator::Tab*>(_tab);
	if (_HasButtonsApart(tab) && (tab != fTopTab || !rect.IsValid()
			|| (tab->flags & B_NOT_MINIMIZABLE) != 0)) {
		_DrawUnusedButton(tab, rect, GLYPH_MINIMIZE);
		return;
	}

	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->minimizePressed ? 0 : 2);
	ServerBitmap* bitmap = tab->minimizeBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_MINIMIZE, tab->minimizePressed,
			rect.IntegerWidth() + _ButtonExtra(tab), rect.IntegerHeight() + _ButtonExtra(tab));
		tab->minimizeBitmaps[index] = bitmap;
	}

	_DrawButtonBitmap(bitmap, direct, rect);
}


// The windows of a stack share the boxes of the front one. The others draw none, and a button the
// front window does not have keeps its box, with a faint mark.
void
NocturneDecorator::_DrawUnusedButton(Decorator::Tab* tab, const BRect& rect, Glyph glyph)
{
	if (tab != fTopTab || !rect.IsValid())
		return;

	ComponentColors colors;
	_GetComponentColors(COMPONENT_ZOOM_BUTTON, colors, tab);
	colors[COLOR_BUTTON] = MixColors(colors[COLOR_BUTTON_LIGHT], colors[COLOR_BUTTON], 0.3f);
	_DrawApartGlyph(fDrawingEngine, rect, false, colors, glyph);
}


// The base class draws the close and zoom buttons only.
void
NocturneDecorator::_DrawButtons(Decorator::Tab* tab, const BRect& invalid)
{
	TabDecorator::_DrawButtons(tab, invalid);
	if ((tab->flags & B_NOT_MINIMIZABLE) == 0 && invalid.Intersects(tab->minimizeRect))
		_DrawMinimize(tab, false, tab->minimizeRect);
}


// The corner of a resizable window grabs the pointer in a right triangle, with its right angle at
// the window's corner. App_server only asks the decorator about the pixels in its footprint, so
// the triangle is part of the footprint and is drawn as a wedge: it takes those pixels from the
// window's content. The length of its legs is 0 for a window that cannot be resized this way.
float
NocturneDecorator::_ResizeTriangleLeg() const
{
	if (fTopTab == NULL || (fTopTab->flags & B_NOT_RESIZABLE) != 0
		|| !fBottomBorder.IsValid() || !fRightBorder.IsValid())
		return 0;

	switch (static_cast<int>(fTopTab->look)) {
		case B_TITLED_WINDOW_LOOK:
		case B_MODAL_WINDOW_LOOK:
		case B_FLOATING_WINDOW_LOOK:
			break;

		default:
			return 0;
	}

	return Nocturne::ResizeTriangleLeg(Nocturne::HeaderScale(fDrawState.Font().Size()));
}


bool
NocturneDecorator::_InResizeTriangle(BPoint where) const
{
	float leg = _ResizeTriangleLeg();
	if (leg <= 0)
		return false;

	float reachRight = fBottomBorder.right - where.x;
	float reachUp = fBottomBorder.bottom - where.y;
	return reachRight >= 0 && reachUp >= 0 && reachRight + reachUp <= leg;
}


// The base class does not know the minimize button's rectangle.
Decorator::Region
NocturneDecorator::RegionAt(BPoint where, int32& tab) const
{
	AutoReadLocker locker(fLocker);

	if (_InResizeTriangle(where))
		return REGION_RIGHT_BOTTOM_CORNER;

	if (_HasButtonsApart(fTopTab) && _ButtonsApartRect().Contains(where)) {
		tab = fTabList.IndexOf(fTopTab);
		if (fTopTab->closeRect.Contains(where) && (fTopTab->flags & B_NOT_CLOSABLE) == 0)
			return REGION_CLOSE_BUTTON;
		if (fTopTab->zoomRect.Contains(where) && (fTopTab->flags & B_NOT_ZOOMABLE) == 0)
			return REGION_ZOOM_BUTTON;
		if (fTopTab->minimizeRect.Contains(where) && (fTopTab->flags & B_NOT_MINIMIZABLE) == 0)
			return REGION_MINIMIZE_BUTTON;
		// a button the front window does not have: as good as its tab
		return REGION_TAB;
	}

	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		Decorator::Tab* candidate = fTabList.ItemAt(i);
		if (candidate->minimizeRect.IsValid() && candidate->minimizeRect.Contains(where)
			&& (candidate->flags & B_NOT_MINIMIZABLE) == 0) {
			tab = i;
			return REGION_MINIMIZE_BUTTON;
		}
	}

	locker.Unlock();
	return TabDecorator::RegionAt(where, tab);
}


// #pragma mark - Placing the buttons


// Haiku sizes a tab for two buttons. The extra inset makes room for the third, so a title that
// fits in a tab is not cut because of it.
void
NocturneDecorator::_GetButtonSizeAndOffset(const BRect& tabRect, float* offset, float* size,
	float* inset) const
{
	TabDecorator::_GetButtonSizeAndOffset(tabRect, offset, size, inset);
	*inset += (*offset + *size) / 2;
}


// Haiku's TabDecorator puts the zoom button at the right end of the tab and lays the tab out in a
// private method that cannot be overridden. So after every step that lays tabs out, the buttons are
// moved to their own places and the title is cut to the room that is left.
void
NocturneDecorator::_DoLayout()
{
	TabDecorator::_DoLayout();
	_PlaceButtons();
}


void
NocturneDecorator::_DoTabLayout()
{
	TabDecorator::_DoTabLayout();
	_FitTabs();
	_PlaceButtons();
}


void
NocturneDecorator::_SetFocus(Decorator::Tab* tab)
{
	TabDecorator::_SetFocus(tab);
	_PlaceButtons();
}


bool
NocturneDecorator::_SetTabLocation(Decorator::Tab* tab, float location, bool isShifting,
	BRegion* updateRegion)
{
	bool slides = fTabList.CountItems() == 1 && _HasButtonsApart(tab) && tab->tabRect.IsValid();
	float most = 0;
	if (slides) {
		// Haiku lets the tab slide to the end of the window, but the boxes are there
		most = std::max(0.0f, Nocturne::TabRoom(fLeftBorder.left, fRightBorder.right,
			_MakeTabButtons().left, Nocturne::HeaderScale(fDrawState.Font().Size()))
			- tab->tabRect.Width());
		location = std::min(location, most);
	}

	bool result = TabDecorator::_SetTabLocation(tab, location, isShifting, updateRegion);
	if (slides && result) {
		tab->tabLocation = most > 0 ? tab->tabOffset / most : 0;
		_IncludeFrameCorners(updateRegion);
	}
	_PlaceButtons();
	return result;
}


// Haiku moves the close and zoom rectangles with the window, but does not know the minimize one.
void
NocturneDecorator::_MoveBy(BPoint offset)
{
	TabDecorator::_MoveBy(offset);
	for (int32 i = 0; i < fTabList.CountItems(); i++)
		fTabList.ItemAt(i)->minimizeRect.OffsetBy(offset);
}


// The wedge in the bottom right corner lies inside the two borders, which Haiku redraws only where
// they are new. Without the old wedge in the dirty region, a resize leaves a trail of wedge pixels
// along the border.
void
NocturneDecorator::_ResizeBy(BPoint offset, BRegion* dirty)
{
	BRect oldBottom = fBottomBorder;
	BRect oldRight = fRightBorder;
	BRect oldBar = fTitleBarRect;
	BRect oldButtons = _ButtonsApartRect();
	TabDecorator::_ResizeBy(offset, dirty);
	_FitTabs();
	_PlaceButtons();

	if (dirty == NULL)
		return;

	// the bar's width follows the window's, and a tab gives way to the boxes
	if (fTitleBarRect.IsValid() && fTitleBarRect != oldBar) {
		dirty->Include(oldBar | fTitleBarRect);
		_IncludeFrameCorners(dirty);
	}
	BRect buttons = _ButtonsApartRect();
	if (buttons.IsValid() && buttons != oldButtons) {
		dirty->Include(oldButtons);
		dirty->Include(buttons);
	}
	dirty->Include(ResizeCorner(oldBottom));
	dirty->Include(ResizeCorner(fBottomBorder));
}


// The boxes are outside of what the base class marks dirty here, and a window that joins or leaves
// a stack can change how many there are. It can also change the look of the buttons, from a bar to
// boxes and back, so the pictures of them are made again.
bool
NocturneDecorator::_AddTab(DesktopSettings& settings, int32 index, BRegion* updateRegion)
{
	bool result = TabDecorator::_AddTab(settings, index, updateRegion);
	_InvalidateBitmaps();
	_IncludeButtonsStrip(updateRegion);
	return result;
}


bool
NocturneDecorator::_RemoveTab(int32 index, BRegion* updateRegion)
{
	bool result = TabDecorator::_RemoveTab(index, updateRegion);
	_InvalidateBitmaps();
	_IncludeButtonsStrip(updateRegion);
	return result;
}


bool
NocturneDecorator::_MoveTab(int32 from, int32 to, bool isMoving, BRegion* updateRegion)
{
	bool result = TabDecorator::_MoveTab(from, to, isMoving, updateRegion);
	_PlaceButtons();
	return result;
}


// Everything above the frame, from the window's left edge to its right one.
void
NocturneDecorator::_IncludeButtonsStrip(BRegion* updateRegion) const
{
	if (updateRegion == NULL || !_HasButtonsApart(fTopTab) || !fTitleBarRect.IsValid())
		return;
	updateRegion->Include(BRect(fLeftBorder.left, fTitleBarRect.top, fRightBorder.right,
		fTitleBarRect.bottom));
	_IncludeFrameCorners(updateRegion);
}


// The top corners of the frame are square under a tab and rounded beside it, so they change when a
// tab comes or goes.
void
NocturneDecorator::_IncludeFrameCorners(BRegion* updateRegion) const
{
	if (updateRegion != NULL && _HasWideFrame() && fTopBorder.IsValid())
		updateRegion->Include(fTopBorder);
}


void
NocturneDecorator::_PlaceButtons()
{
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		Decorator::Tab* tab = fTabList.ItemAt(i);
		if (tab != NULL && tab->tabRect.IsValid())
			_PlaceButtons(tab);
	}
}


// The bar spans the window from its left border to its right one, so its rectangle follows the
// window's size, not the title's. The three buttons are at its right end.
void
NocturneDecorator::_PlaceButtonsInBar(Decorator::Tab* tab)
{
	float scale = Nocturne::HeaderScale(fDrawState.Font().Size());
	float height = floorf(Nocturne::kHeaderBarHeight * scale);
	tab->tabRect.Set(fLeftBorder.left, fTopBorder.top - height + 1, fRightBorder.right,
		fTopBorder.top);
	tab->tabOffset = 0;
	tab->minTabSize = Nocturne::HeaderMinimumWidth(scale);
	fTitleBarRect = tab->tabRect;
	fTabsRegion = fTitleBarRect;

	Nocturne::HeaderLayout layout = Nocturne::MakeHeaderLayout(tab->tabRect, scale,
		(tab->flags & B_NOT_CLOSABLE) == 0, (tab->flags & B_NOT_ZOOMABLE) == 0,
		(tab->flags & B_NOT_MINIMIZABLE) == 0);
	tab->closeRect = layout.close;
	tab->zoomRect = layout.zoom;
	tab->minimizeRect = layout.minimize;

	tab->truncatedTitle = Title(tab);
	fDrawState.Font().TruncateString(&tab->truncatedTitle, B_TRUNCATE_MIDDLE,
		layout.titleRight - layout.titleLeft);
	tab->truncatedTitleLength = tab->truncatedTitle.Length();
}


void
NocturneDecorator::_PlaceButtons(Decorator::Tab* tab)
{
	if (tab->look == kLeftTitledWindowLook)
		return;

	if (_IsHeader(tab)) {
		_PlaceButtonsInBar(tab);
		return;
	}

	if (_HasButtonsApart(tab)) {
		_PlaceButtonsApart(tab);
		return;
	}

	const BRect& tabRect = tab->tabRect;
	float offset;
	float size;
	float inset;
	_GetButtonSizeAndOffset(tabRect, &offset, &size, &inset);

	float top = tabRect.top + offset;
	float left = tabRect.left + offset;
	bool closable = (tab->flags & B_NOT_CLOSABLE) == 0;
	bool zoomable = (tab->flags & B_NOT_ZOOMABLE) == 0;
	bool stackMode = fTabList.CountItems() > 1;

	// the buttons sit closer to each other than Haiku's own spacing
	float gap = floorf(offset / 2);

	// close and zoom, left to right. A hidden button has an invalid rectangle, as in Haiku's
	// layout.
	if (closable) {
		tab->closeRect.Set(left, top, left + size, top + size);
		left += size + gap;
	} else
		tab->closeRect.Set(left, top, left - 1, top - 1);

	if (stackMode && !IsFocus(tab))
		tab->zoomRect.Set(0, 0, 0, 0);
	else if (zoomable) {
		tab->zoomRect.Set(left, top, left + size, top + size);
		left += size + gap;
	} else
		tab->zoomRect.Set(left, top, left - 1, top - 1);

	// there is no minimize button: a double click on the tab minimizes the window
	tab->minimizeRect.Set(left, top, left - 1, top - 1);

	// the title gets what is right of the buttons
	float room = (tabRect.right - left) - tab->textOffset;
	uint8 truncateMode = B_TRUNCATE_MIDDLE;
	if (stackMode && tabRect.Width() < 100)
		truncateMode = B_TRUNCATE_END;
	tab->truncatedTitle = Title(tab);
	fDrawState.Font().TruncateString(&tab->truncatedTitle, truncateMode, room);
	tab->truncatedTitleLength = tab->truncatedTitle.Length();
}


// #pragma mark - Private methods


void
NocturneDecorator::_DrawButtonBitmap(ServerBitmap* bitmap, bool direct,
	BRect rect)
{
	if (bitmap == NULL)
		return;

	bool copyToFrontEnabled = fDrawingEngine->CopyToFrontEnabled();
	fDrawingEngine->SetCopyToFrontEnabled(direct);
	drawing_mode oldMode;
	fDrawingEngine->SetDrawingMode(B_OP_OVER, oldMode);
	fDrawingEngine->DrawBitmap(bitmap, rect.OffsetToCopy(0, 0), rect);
	fDrawingEngine->SetDrawingMode(oldMode);
	fDrawingEngine->SetCopyToFrontEnabled(copyToFrontEnabled);
}


/*!	\brief Draws a framed rectangle with a gradient.
	\param engine The drawing engine to use.
	\param rect The rectangular area to draw in.
	\param down The rectangle should be drawn recessed or not.
	\param colors A button color array of the colors to be used.
*/
void
NocturneDecorator::_DrawBlendedRect(DrawingEngine* engine, const BRect rect,
	bool down, const ComponentColors& colors, Glyph glyph, ButtonStyle style)
{
	if (style == BUTTON_IN_BAR) {
		_DrawHeaderGlyph(engine, rect, down, colors, glyph);
		return;
	}
	if (style == BUTTON_APART) {
		_DrawApartGlyph(engine, rect, down, colors, glyph);
		return;
	}

	// Close is a cross in a 12px outlined square; zoom is a small square and minimize an
	// underscore, both without a box around them. The mark is in the tab's text color. Pressed,
	// the close square is filled, the zoom square is filled and the underscore gets thicker.
	// The background is the darker strip of the tab, not transparent.
	rgb_color background = StripColor(colors[COLOR_BUTTON_LIGHT]);
	engine->FillRect(rect, background);
	float side = std::min(12.0f, std::min(rect.Width(), rect.Height()));
	BRect box(0, 0, side - 1, side - 1);
	box.OffsetTo(floorf(rect.left + (rect.Width() + 1 - side) / 2),
		floorf(rect.top + (rect.Height() + 1 - side) / 2));

	rgb_color color = colors[COLOR_BUTTON];
	switch (glyph) {
		case GLYPH_CLOSE:
		{
			rgb_color mark = color;
			if (down) {
				engine->FillRect(box, color);
				mark = background;
			} else
				engine->StrokeRect(box, color);
			engine->StrokeLine(BPoint(box.left + 3, box.top + 3),
				BPoint(box.right - 3, box.bottom - 3), mark);
			engine->StrokeLine(BPoint(box.right - 3, box.top + 3),
				BPoint(box.left + 3, box.bottom - 3), mark);
			// slightly rounded corners: the corner pixels take the strip color again
			engine->FillRect(BRect(box.left, box.top, box.left, box.top), background);
			engine->FillRect(BRect(box.right, box.top, box.right, box.top), background);
			engine->FillRect(BRect(box.left, box.bottom, box.left, box.bottom), background);
			engine->FillRect(BRect(box.right, box.bottom, box.right, box.bottom), background);
			break;
		}

		case GLYPH_ZOOM:
		{
			BRect mark(box.left + 1, box.top + 1, box.right - 1, box.bottom - 1);
			if (down)
				engine->FillRect(mark, color);
			else
				engine->StrokeRect(mark, color);
			break;
		}

		case GLYPH_MINIMIZE:
			engine->FillRect(BRect(box.left + 1, box.bottom - (down ? 3 : 2), box.right - 1,
				box.bottom - 1), color);
			break;
	}
}


ServerBitmap*
NocturneDecorator::_GetBitmapForButton(Decorator::Tab* tab, Glyph glyph,
	bool down, int32 width, int32 height)
{
	// TODO: the list of shared bitmaps is never freed
	struct decorator_bitmap {
		Glyph				glyph;
		bool				down;
		ButtonStyle			style;
		int32				width;
		int32				height;
		rgb_color			baseColor;
		rgb_color			lightColor;
		UtilityBitmap*		bitmap;
		decorator_bitmap*	next;
	};

	static BLocker sBitmapListLock("decorator lock", true);
	static decorator_bitmap* sBitmapList = NULL;

	ComponentColors colors;
	_GetComponentColors(glyph == GLYPH_CLOSE ? COMPONENT_CLOSE_BUTTON : COMPONENT_ZOOM_BUTTON,
		colors, tab);
	ButtonStyle style = _GetButtonStyle(tab);

	BAutolock locker(sBitmapListLock);

	// search our list for a matching bitmap
	// TODO: use a hash map instead?
	decorator_bitmap* current = sBitmapList;
	while (current) {
		if (current->glyph == glyph && current->down == down
			&& current->style == style
			&& current->width == width && current->height == height
			&& current->baseColor == colors[COLOR_BUTTON]
			&& current->lightColor == colors[COLOR_BUTTON_LIGHT]) {
			return current->bitmap;
		}

		current = current->next;
	}

	static BitmapDrawingEngine* sBitmapDrawingEngine = NULL;

	// didn't find any bitmap, create a new one
	if (sBitmapDrawingEngine == NULL)
		sBitmapDrawingEngine = new(std::nothrow) BitmapDrawingEngine();
	if (sBitmapDrawingEngine == NULL
		|| sBitmapDrawingEngine->SetSize(width, height) != B_OK)
		return NULL;

	BRect rect(0, 0, width - 1, height - 1);

	STRACE(("NocturneDecorator creating bitmap for glyph %d %s at size %ldx%ld\n",
		static_cast<int>(glyph), down ? "down" : "up", width, height));
	_DrawBlendedRect(sBitmapDrawingEngine, rect, down, colors, glyph, style);

	UtilityBitmap* bitmap = sBitmapDrawingEngine->ExportToBitmap(width, height,
		B_RGB32);
	if (bitmap == NULL)
		return NULL;

	// bitmap ready, put it into the list
	decorator_bitmap* entry = new(std::nothrow) decorator_bitmap;
	if (entry == NULL) {
		delete bitmap;
		return NULL;
	}

	entry->glyph = glyph;
	entry->down = down;
	entry->style = style;
	entry->width = width;
	entry->height = height;
	entry->bitmap = bitmap;
	entry->baseColor = colors[COLOR_BUTTON];
	entry->lightColor = colors[COLOR_BUTTON_LIGHT];
	entry->next = sBitmapList;
	sBitmapList = entry;

	return bitmap;
}


void
NocturneDecorator::_GetComponentColors(Component component,
	ComponentColors _colors, Decorator::Tab* tab)
{
	// get the highlight for our component
	Region region = REGION_NONE;
	switch (component) {
		case COMPONENT_TAB:
			region = REGION_TAB;
			break;
		case COMPONENT_CLOSE_BUTTON:
			region = REGION_CLOSE_BUTTON;
			break;
		case COMPONENT_ZOOM_BUTTON:
			region = REGION_ZOOM_BUTTON;
			break;
		case COMPONENT_LEFT_BORDER:
			region = REGION_LEFT_BORDER;
			break;
		case COMPONENT_RIGHT_BORDER:
			region = REGION_RIGHT_BORDER;
			break;
		case COMPONENT_TOP_BORDER:
			region = REGION_TOP_BORDER;
			break;
		case COMPONENT_BOTTOM_BORDER:
			region = REGION_BOTTOM_BORDER;
			break;
		case COMPONENT_RESIZE_CORNER:
			region = REGION_RIGHT_BOTTOM_CORNER;
			break;
	}

	return GetComponentColors(component, RegionHighlight(region), _colors, tab);
}


extern "C" DecorAddOn* (instantiate_decor_addon)(image_id id, const char* name)
{
	return new (std::nothrow)NocturneDecorAddOn(id, name);
}
