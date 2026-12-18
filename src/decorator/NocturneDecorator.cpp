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


/*!	Nocturne decorator: square 1px frame, flat tab, outlined close and zoom
	boxes. Derived from Haiku's FlatDecorator (MIT License, see the authors
	above). Every color comes from the system colors, so the dark and sepia
	palettes work by changing colors only. */


#include "NocturneDecorator.h"

#include <algorithm>
#include <cmath>
#include <new>
#include <stdio.h>

#include <Autolock.h>
#include <Debug.h>
#include <GradientLinear.h>
#include <Rect.h>
#include <Region.h>
#include <View.h>

#include <WindowPrivate.h>

#include "BitmapDrawingEngine.h"
#include "DesktopSettings.h"
#include "DrawingEngine.h"
#include "DrawState.h"
#include "FontManager.h"
#include "PatternHandler.h"
#include "ServerBitmap.h"


//#define DEBUG_DECORATOR
#ifdef DEBUG_DECORATOR
#	define STRACE(x) printf x
#else
#	define STRACE(x) ;
#endif


static const float kBorderResizeLength = 22.0;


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
	rgb_color tabColor = focus ? fFocusTabColor : fNonFocusTabColor;
	rgb_color textColor = focus ? fFocusTextColor : fNonFocusTextColor;
	rgb_color frame = focus ? fFocusFrameColor : fNonFocusFrameColor;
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
				_colors[0] = fFocusTabColor;
				_colors[1] = fFocusTabColor;
			}
			break;
	}
}


void
NocturneDecorator::UpdateColors(DesktopSettings& settings)
{
	TabDecorator::UpdateColors(settings);
	fBodyColor = settings.UIColor(B_PANEL_BACKGROUND_COLOR);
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


// The top corners of every tab are rounded: the pixels of the corner are taken out of the
// window's footprint, so the desktop shows through them. The tab is a flat fill, so the cut
// needs no outline of its own.
void
NocturneDecorator::_GetFootprint(BRegion* region)
{
	TabDecorator::_GetFootprint(region);

	// pixels to cut from the top row down, for a radius of 6
	static const int32 kCornerCut[] = {4, 2, 1, 1};
	for (int32 index = 0; index < fTabList.CountItems(); index++) {
		const BRect& tabRect = fTabList.ItemAt(index)->tabRect;
		if (!tabRect.IsValid() || fTabList.ItemAt(index)->look == kLeftTitledWindowLook)
			continue;
		for (int32 row = 0; row < 4; row++) {
			float top = tabRect.top + row;
			region->Exclude(BRect(tabRect.left, top, tabRect.left + kCornerCut[row] - 1, top));
			region->Exclude(BRect(tabRect.right - kCornerCut[row] + 1, top, tabRect.right, top));
		}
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
	switch ((int)fTopTab->look) {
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

				for (int8 i = 0; i < 5; i++) {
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
				// It turns yellow while the window has the focus.
				rgb_color tip = IsFocus(fTopTab) ? fFocusTabColor
					: tint_color(colors[4], B_LIGHTEN_2_TINT);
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
				if (!rect.Intersects(BRect(fRightBorder.right - kBorderResizeLength,
					fBottomBorder.bottom - kBorderResizeLength, fRightBorder.right - 1,
					fBottomBorder.bottom - 1)))
					break;

				// A triangle in the bottom right corner shows where to grab the
				// window. The window content starts right after the thin
				// borders, so the triangle is drawn only inside the two border
				// bands, as a wedge that grows toward the corner.
				rgb_color tip = IsFocus(fTopTab) ? fFocusTabColor
					: tint_color(colors[0], B_LIGHTEN_2_TINT);
				int32 thickness = static_cast<int32>(fBorderWidth);
				for (int32 i = 1; i < thickness; i++) {
					float length = kBorderResizeLength - i;
					fDrawingEngine->StrokeLine(
						BPoint(fBottomBorder.right - length, fBottomBorder.bottom - i),
						BPoint(fBottomBorder.right, fBottomBorder.bottom - i), tip);
					fDrawingEngine->StrokeLine(
						BPoint(fRightBorder.right - i, fRightBorder.bottom - length),
						BPoint(fRightBorder.right - i, fRightBorder.bottom), tip);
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
	if (tab->look != kLeftTitledWindowLook) {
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

	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->closePressed ? 0 : 2);
	ServerBitmap* bitmap = tab->closeBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_CLOSE,
			tab->closePressed, rect.IntegerWidth(), rect.IntegerHeight());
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
	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->zoomPressed ? 0 : 2);
	ServerBitmap* bitmap = tab->zoomBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_ZOOM,
			tab->zoomPressed, rect.IntegerWidth(), rect.IntegerHeight());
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
	int32 index = (tab->buttonFocus ? 0 : 1) + (tab->minimizePressed ? 0 : 2);
	ServerBitmap* bitmap = tab->minimizeBitmaps[index];
	if (bitmap == NULL) {
		bitmap = _GetBitmapForButton(tab, GLYPH_MINIMIZE, tab->minimizePressed,
			rect.IntegerWidth(), rect.IntegerHeight());
		tab->minimizeBitmaps[index] = bitmap;
	}

	_DrawButtonBitmap(bitmap, direct, rect);
}


// The base class draws the close and zoom buttons only.
void
NocturneDecorator::_DrawButtons(Decorator::Tab* tab, const BRect& invalid)
{
	TabDecorator::_DrawButtons(tab, invalid);
	if ((tab->flags & B_NOT_MINIMIZABLE) == 0 && invalid.Intersects(tab->minimizeRect))
		_DrawMinimize(tab, false, tab->minimizeRect);
}


// The base class does not know the minimize button's rectangle.
Decorator::Region
NocturneDecorator::RegionAt(BPoint where, int32& tab) const
{
	AutoReadLocker locker(fLocker);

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


// #pragma mark - Buttons on the left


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
// private method that cannot be overridden. So after every step that lays tabs out, the zoom
// button is moved next to the close button and the title is cut to the room that is left.
void
NocturneDecorator::_DoLayout()
{
	TabDecorator::_DoLayout();
	_PlaceButtonsLeft();
}


void
NocturneDecorator::_DoTabLayout()
{
	TabDecorator::_DoTabLayout();
	_PlaceButtonsLeft();
}


void
NocturneDecorator::_SetFocus(Decorator::Tab* tab)
{
	TabDecorator::_SetFocus(tab);
	_PlaceButtonsLeft();
}


bool
NocturneDecorator::_SetTabLocation(Decorator::Tab* tab, float location, bool isShifting,
	BRegion* updateRegion)
{
	bool result = TabDecorator::_SetTabLocation(tab, location, isShifting, updateRegion);
	_PlaceButtonsLeft();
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
	TabDecorator::_ResizeBy(offset, dirty);
	_PlaceButtonsLeft();

	if (dirty == NULL)
		return;
	dirty->Include(BRect(oldBottom.right - kBorderResizeLength, oldBottom.top, oldBottom.right,
		oldBottom.bottom));
	dirty->Include(BRect(oldRight.left, oldRight.bottom - kBorderResizeLength, oldRight.right,
		oldRight.bottom));
	dirty->Include(BRect(fBottomBorder.right - kBorderResizeLength, fBottomBorder.top,
		fBottomBorder.right, fBottomBorder.bottom));
	dirty->Include(BRect(fRightBorder.left, fRightBorder.bottom - kBorderResizeLength,
		fRightBorder.right, fRightBorder.bottom));
}


bool
NocturneDecorator::_MoveTab(int32 from, int32 to, bool isMoving, BRegion* updateRegion)
{
	bool result = TabDecorator::_MoveTab(from, to, isMoving, updateRegion);
	_PlaceButtonsLeft();
	return result;
}


void
NocturneDecorator::_PlaceButtonsLeft()
{
	for (int32 i = 0; i < fTabList.CountItems(); i++) {
		Decorator::Tab* tab = fTabList.ItemAt(i);
		if (tab != NULL && tab->tabRect.IsValid())
			_PlaceButtonsLeft(tab);
	}
}


void
NocturneDecorator::_PlaceButtonsLeft(Decorator::Tab* tab)
{
	if (tab->look == kLeftTitledWindowLook)
		return;

	const BRect& tabRect = tab->tabRect;
	float offset;
	float size;
	float inset;
	_GetButtonSizeAndOffset(tabRect, &offset, &size, &inset);

	float top = tabRect.top + offset;
	float left = tabRect.left + offset;
	bool closable = (tab->flags & B_NOT_CLOSABLE) == 0;
	bool zoomable = (tab->flags & B_NOT_ZOOMABLE) == 0;
	bool minimizable = (tab->flags & B_NOT_MINIMIZABLE) == 0;
	bool stackMode = fTabList.CountItems() > 1;

	// the buttons sit closer to each other than Haiku's own spacing
	float gap = floorf(offset / 2);

	// close, zoom and minimize, left to right. A hidden button has an invalid rectangle, as in
	// Haiku's layout.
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

	if (minimizable && !(stackMode && !IsFocus(tab))) {
		tab->minimizeRect.Set(left, top, left + size, top + size);
		left += size + gap;
	} else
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
	bool down, const ComponentColors& colors, Glyph glyph)
{
	// Each button is a small raised key on the darker strip of the tab: a 12px square that is
	// light at the top and the tab's own color at the bottom, with a dark rim. Close is a bold
	// cross, zoom two overlapping squares and minimize a bold underscore, all in the tab's
	// text color. Pressed, the key is dark and the mark takes the strip's color.
	rgb_color background = StripColor(colors[COLOR_BUTTON_LIGHT]);
	engine->FillRect(rect, background);
	float side = std::min(12.0f, std::min(rect.Width(), rect.Height()));
	BRect box(0, 0, side - 1, side - 1);
	box.OffsetTo(floorf(rect.left + (rect.Width() + 1 - side) / 2),
		floorf(rect.top + (rect.Height() + 1 - side) / 2));

	rgb_color mark = colors[COLOR_BUTTON];
	rgb_color tab = colors[COLOR_BUTTON_LIGHT];
	rgb_color top = tint_color(tab, B_LIGHTEN_2_TINT);
	rgb_color bottom = tab;
	rgb_color rim = tint_color(tab, B_DARKEN_3_TINT);
	if (down) {
		top = tint_color(tab, B_DARKEN_2_TINT);
		bottom = tint_color(tab, B_DARKEN_3_TINT);
		rim = mark;
		mark = background;
	}

	// the key: a gradient inside a rim, the four corner pixels left to the strip
	int32 rows = box.IntegerHeight() + 1;
	for (int32 row = 0; row < rows; row++) {
		float position = rows > 1 ? static_cast<float>(row) / (rows - 1) : 0;
		rgb_color color = {
			blend_color_value(top.red, bottom.red, position),
			blend_color_value(top.green, bottom.green, position),
			blend_color_value(top.blue, bottom.blue, position), 255};
		engine->FillRect(BRect(box.left, box.top + row, box.right, box.top + row), color);
	}
	engine->StrokeRect(box, rim);
	engine->FillRect(BRect(box.left, box.top, box.left, box.top), background);
	engine->FillRect(BRect(box.right, box.top, box.right, box.top), background);
	engine->FillRect(BRect(box.left, box.bottom, box.left, box.bottom), background);
	engine->FillRect(BRect(box.right, box.bottom, box.right, box.bottom), background);

	switch (glyph) {
		case GLYPH_CLOSE:
		{
			// each diagonal is drawn twice, one pixel apart, so the cross is bold
			for (int32 shift = 0; shift < 2; shift++) {
				engine->StrokeLine(BPoint(box.left + 2 + shift, box.top + 2),
					BPoint(box.right - 3 + shift, box.bottom - 3), mark);
				engine->StrokeLine(BPoint(box.right - 2 - shift, box.top + 2),
					BPoint(box.left + 3 - shift, box.bottom - 3), mark);
			}
			break;
		}

		case GLYPH_ZOOM:
		{
			// the square behind, then the one in front with the key's color inside it
			engine->StrokeRect(BRect(box.left + 4, box.top + 2, box.right - 2, box.top + 8), mark);
			BRect front(box.left + 2, box.top + 4, box.right - 4, box.bottom - 2);
			engine->FillRect(front, top);
			engine->StrokeRect(front, mark);
			break;
		}

		case GLYPH_MINIMIZE:
			engine->FillRect(BRect(box.left + 2, box.bottom - 4, box.right - 2, box.bottom - 3),
				mark);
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

	BAutolock locker(sBitmapListLock);

	// search our list for a matching bitmap
	// TODO: use a hash map instead?
	decorator_bitmap* current = sBitmapList;
	while (current) {
		if (current->glyph == glyph && current->down == down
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
	_DrawBlendedRect(sBitmapDrawingEngine, rect, down, colors, glyph);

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
