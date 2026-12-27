/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "WifiItem.h"

#include <Font.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <ListItem.h>
#include <NetworkDevice.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "NetworkDefs.h"
#include "NetworkWifi.h"
#include "WifiNetworks.h"


WifiItem::WifiItem(const wireless_network& network, bool connected)
	:
	BListItem(),
	fName(network.name),
	fSecurity(SecurityText(network)),
	fSignal(network.signal_strength),
	fConnected(connected),
	fSaved((network.flags & B_NETWORK_IS_PERSISTENT) != 0)
{
}


void
WifiItem::Update(BView* owner, const BFont* font)
{
	BListItem::Update(owner, font);
	SetHeight(48);
}


void
WifiItem::DrawItem(BView* owner, BRect frame, bool complete)
{
	rgb_color background = IsSelected() ? ui_color(B_LIST_SELECTED_BACKGROUND_COLOR)
		: ui_color(B_LIST_BACKGROUND_COLOR);
	rgb_color text = IsSelected() ? ui_color(B_LIST_SELECTED_ITEM_TEXT_COLOR)
		: ui_color(B_LIST_ITEM_TEXT_COLOR);
	rgb_color quiet = Blend(text, background, 0.45f);

	owner->SetHighColor(background);
	owner->FillRect(frame);
	owner->SetDrawingMode(B_OP_COPY);

	// status dot
	owner->SetHighColor(fConnected ? kUpColor : Blend(text, background, 0.8f));
	owner->SetPenSize(1);
	owner->FillEllipse(BPoint(frame.left + 16, frame.top + 24), 4, 4);

	BFont bold(be_bold_font);
	owner->SetFont(&bold);
	owner->SetHighColor(text);
	float nameBottom = frame.top + 21;
	owner->DrawString(fName.String(), BPoint(frame.left + 32, nameBottom));

	owner->SetFont(be_plain_font);
	owner->SetHighColor(quiet);
	BString detail = fSecurity;
	if (fConnected)
		detail << "  \xc2\xb7  Connected";
	else if (fSaved)
		detail << "  \xc2\xb7  Saved";
	owner->DrawString(detail.String(), BPoint(frame.left + 32, frame.top + 38));

	// signal bars, the strong ones filled
	int32 level = (static_cast<int32>(fSignal) + 24) / 25;
	for (int32 i = 0; i < 4; i++) {
		float height = 5 + i * 4;
		float left = frame.right - 16 - (4 - i) * 7;
		owner->SetHighColor(i < level ? text : Blend(text, background, 0.8f));
		owner->FillRoundRect(BRect(left, frame.top + 31 - height, left + 4, frame.top + 31),
			1, 1);
	}
}


rgb_color
WifiItem::Blend(rgb_color from, rgb_color to, float amount)
{
	rgb_color color;
	color.red = static_cast<uint8>(from.red + (to.red - from.red) * amount);
	color.green = static_cast<uint8>(from.green + (to.green - from.green) * amount);
	color.blue = static_cast<uint8>(from.blue + (to.blue - from.blue) * amount);
	color.alpha = 255;
	return color;
}
