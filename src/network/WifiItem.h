/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef WIFI_ITEM_H
#define WIFI_ITEM_H


#include <Font.h>
#include <GraphicsDefs.h>
#include <ListItem.h>
#include <NetworkDevice.h>
#include <String.h>
#include <View.h>


class WifiItem : public BListItem {
public:
	WifiItem(const wireless_network& network, bool connected);
	virtual void Update(BView* owner, const BFont* font);
	virtual void DrawItem(BView* owner, BRect frame, bool complete);

private:
	static rgb_color Blend(rgb_color from, rgb_color to, float amount);

	BString fName;
	BString fSecurity;
	uint8 fSignal;
	bool fConnected;
	bool fSaved;
};


#endif	// WIFI_ITEM_H
