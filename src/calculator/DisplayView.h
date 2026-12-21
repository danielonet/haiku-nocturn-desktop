/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef DISPLAY_VIEW_H
#define DISPLAY_VIEW_H


#include <String.h>
#include <View.h>


class DisplayView : public BView {
public:
	DisplayView();
	virtual BSize MinSize();
	virtual BSize MaxSize();
	void SetExpression(const char* expression);
	void SetResult(const char* result);
	// A mistake in the expression, shown small at the right of the badges.
	void SetProblem(const char* problem);
	void SetBadges(bool second, bool degrees, bool hyperbolic, bool memory);
	virtual void Draw(BRect);
	virtual void MouseDown(BPoint);
	virtual void KeyDown(const char* bytes, int32 count);

private:
	// One small label; lit, it is dark with cream letters, otherwise an outline. Gives its width.
	float _Badge(float left, float top, const char* label, bool lit);

	BString fExpression;
	BString fResult;
	BString fProblem;
	bool fSecond;
	bool fDegrees;
	bool fHyperbolic;
	bool fMemory;
};


#endif	// DISPLAY_VIEW_H
