/*
 * Copyright 2001-2015 Haiku, Inc.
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
 */
#ifndef NOCTURNE_DECORATOR_H
#define NOCTURNE_DECORATOR_H


#include "TabDecorator.h"
#include "DecorManager.h"
#include "NocturneHeader.h"
#include "NocturneTab.h"


class Desktop;
class ServerBitmap;

class NocturneDecorAddOn : public DecorAddOn {
public:
								NocturneDecorAddOn(image_id id, const char* name);

protected:
	virtual Decorator*			_AllocateDecorator(DesktopSettings& settings,
									BRect rect, Desktop* desktop);
};

class NocturneDecorator: public TabDecorator {
public:
			// Public for the gcc 2.95 of the 32-bit Haiku, which may not take a private type as
			// what a method returns.
			enum ButtonStyle {
				BUTTON_IN_TAB,
				BUTTON_IN_BAR,
				BUTTON_APART
			};

								NocturneDecorator(DesktopSettings& settings,
									BRect frame, Desktop* desktop);
	virtual						~NocturneDecorator();

	virtual	void				GetComponentColors(Component component,
									uint8 highlight, ComponentColors _colors,
									Decorator::Tab* tab = NULL);

	virtual void				UpdateColors(DesktopSettings& settings);

	virtual	Region				RegionAt(BPoint where, int32& tab) const;

	virtual	void				Draw(BRect updateRect);
	virtual	void				Draw();
	virtual	void				DrawMinimize(int32 tabIndex);

protected:
	virtual	void				_GetButtonSizeAndOffset(const BRect& tabRect,
									float* offset, float* size,
									float* inset) const;
	virtual	void				_DoLayout();
	virtual	void				_DoTabLayout();
	virtual	void				_SetFocus(Decorator::Tab* tab);
	virtual	bool				_SetTabLocation(Decorator::Tab* tab,
									float location, bool isShifting,
									BRegion* updateRegion = NULL);
	virtual	void				_MoveBy(BPoint offset);
	virtual	void				_ResizeBy(BPoint offset, BRegion* dirty);
	virtual	bool				_AddTab(DesktopSettings& settings, int32 index,
									BRegion* updateRegion = NULL);
	virtual	bool				_RemoveTab(int32 index, BRegion* updateRegion = NULL);
	virtual	bool				_MoveTab(int32 from, int32 to, bool isMoving,
									BRegion* updateRegion = NULL);

	virtual	void				_GetFootprint(BRegion* region);

	virtual	void				_DrawFrame(BRect rect);

	virtual	void				_DrawTab(Decorator::Tab* tab, BRect r);
	virtual	void				_DrawTitle(Decorator::Tab* tab, BRect r);
	virtual	void				_DrawClose(Decorator::Tab* tab, bool direct,
									BRect rect);
	virtual	void				_DrawZoom(Decorator::Tab* tab, bool direct,
									BRect rect);
	virtual	void				_DrawMinimize(Decorator::Tab* tab, bool direct,
									BRect rect);
	virtual	void				_DrawButtons(Decorator::Tab* tab,
									const BRect& invalid);

private:
			enum Glyph {
				GLYPH_CLOSE,
				GLYPH_ZOOM,
				GLYPH_MINIMIZE
			};

			rgb_color			fBodyColor;
			rgb_color			fPrimaryTextColor;
			bool				fHeaderBar;
			team_id				fIconTeam;
			Desktop*			fOwnerDesktop;

			float				_ResizeTriangleLeg() const;
			bool				_InResizeTriangle(BPoint where) const;
			rgb_color			_ResizeWedgeColor(bool focus) const;
			bool				_IsHeader(const Decorator::Tab* tab) const;
			int32				_ButtonExtra(const Decorator::Tab* tab) const;
			ButtonStyle			_GetButtonStyle(const Decorator::Tab* tab) const;
			rgb_color			_HeaderBarColor(bool focus) const;
			void				_GetHeaderColors(Component component, uint8 highlight,
									ComponentColors _colors, bool focus) const;
			void				_PlaceButtonsInBar(Decorator::Tab* tab);
			void				_DrawHeaderBar(Decorator::Tab* tab, BRect invalid);
			void				_DrawHeaderIcon(Decorator::Tab* tab);
			void				_DrawAppIcon(team_id team, const BRect& target,
									const ComponentColors& colors);
			void				_FindClientTeam();
			team_id				_ClientTeam(const Decorator::Tab* tab) const;
			void				_DrawHeaderGlyph(DrawingEngine* engine, const BRect rect,
									bool down, const ComponentColors& colors, Glyph glyph);

			bool				_HasButtonsApart(const Decorator::Tab* tab) const;
			bool				_HasWideFrame() const;
			bool				_TabCoversCorner(bool right) const;
			void				_GetWideFrameColors(Component component, uint8 highlight,
									ComponentColors _colors, bool focus) const;
			Nocturne::TabButtons	_MakeTabButtons() const;
			BRect				_ButtonsApartRect() const;
			void				_FitTabs();
			void				_PlaceButtonsApart(Decorator::Tab* tab);
			void				_DrawTabWithIcon(Decorator::Tab* tab);
			void				_DrawWideFrame(const BRect& invalid);
			void				_DrawKnobInFrame();
			void				_DrawButtonsApart(const BRect& invalid);
			void				_DrawUnusedButton(Decorator::Tab* tab, const BRect& rect,
									Glyph glyph);
			void				_DrawApartGlyph(DrawingEngine* engine, const BRect& rect,
									bool down, const ComponentColors& colors, Glyph glyph);
			void				_IncludeButtonsStrip(BRegion* updateRegion) const;
			void				_IncludeFrameCorners(BRegion* updateRegion) const;

			void				_PlaceButtons();
			void				_PlaceButtons(Decorator::Tab* tab);

 			void				_DrawButtonBitmap(ServerBitmap* bitmap,
 									bool direct, BRect rect);
			void				_DrawBlendedRect(DrawingEngine *engine,
									const BRect rect, bool down,
									const ComponentColors& colors,
									Glyph glyph, ButtonStyle style);
			ServerBitmap*		_GetBitmapForButton(Decorator::Tab* tab,
									Glyph glyph, bool down, int32 width,
									int32 height);

			void				_GetComponentColors(Component component,
									ComponentColors _colors,
									Decorator::Tab* tab = NULL);
};


#endif	// NOCTURNE_DECORATOR_H
