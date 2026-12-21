/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef THEME_ROW_H
#define THEME_ROW_H


#include <GraphicsDefs.h>
#include <View.h>


class ThemeRow : public BView {
public:
	ThemeRow(const char* value, const char* title, const char* subtitle, rgb_color paper,
		rgb_color ink, rgb_color mark);
	const BString& Value() const;
	void SetSelected(bool selected);
	virtual void Draw(BRect updateRect);
	virtual void MouseDown(BPoint where);

private:
	BString fValue;
	BString fTitle;
	BString fSubtitle;
	rgb_color fPaper;
	rgb_color fInk;
	rgb_color fMark;
	bool fSelected;
};


#endif	// THEME_ROW_H
