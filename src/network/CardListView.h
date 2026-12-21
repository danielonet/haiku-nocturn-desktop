/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef CARD_LIST_VIEW_H
#define CARD_LIST_VIEW_H


#include <vector>

#include <SupportDefs.h>
#include <View.h>

#include "Card.h"


class CardListView : public BView {
public:
	CardListView(const char* name);
	void SetCards(const std::vector<Card>& cards);
	virtual void AttachedToWindow();
	virtual void FrameResized(float, float);
	virtual void Draw(BRect);

private:
	static const int32 kGap = 12;
	static const int32 kRow = 22;

	float _CardHeight(const Card& card) const;
	void _UpdateScrollBar();

	std::vector<Card> fCards;
	float fHeight;
};


#endif	// CARD_LIST_VIEW_H
