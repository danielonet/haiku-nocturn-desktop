/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CARDS_VIEW_H
#define CARDS_VIEW_H


#include <vector>

#include <Font.h>
#include <String.h>
#include <View.h>

#include "NocturneUpdates.h"
#include "UpdatesDefs.h"


class CardsView : public BView {
public:
	CardsView();
	~CardsView();
	void SetItems(const std::vector<Nocturne::UpdateItem>& items);
	void SetFilter(int32 filter);
	void SetSearch(const char* search);
	void SetSort(int32 sort);
	void SetRestartOnly(bool only);
	int32 Filter() const;
	std::vector<Card*>& Cards();
	Card* Find(const BString& name);
	virtual void FrameResized(float width, float height);
	virtual void AttachedToWindow();
	virtual void Draw(BRect updateRect);
	virtual void MouseDown(BPoint where);

private:
	void _Clear();
	int32 _Columns() const;
	float _CardWidth() const;
	BRect _CardFrame(int32 index) const;
	BRect _BoxFrame(BRect card) const;
	BRect _ButtonFrame(BRect card) const;
	bool _Matches(const Card& card) const;
	void _Layout();
	// A small rounded label whose right edge is at right; returns its left edge.
	float _DrawPill(float right, float top, const char* label, rgb_color color, const BFont& font);
	void _DrawCard(const Card& card, BRect frame);

	std::vector<Card*> fCards;
	std::vector<int32> fVisible;
	int32 fFilter;
	int32 fSort;
	bool fRestartOnly;
	BString fSearch;
};


#endif	// CARDS_VIEW_H
