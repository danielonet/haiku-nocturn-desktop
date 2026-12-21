/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherColors.h"

#include <InterfaceDefs.h>

#include "NocturneDrawing.h"


rgb_color
FieldColor()
{
	return Nocturne::MixColor(ui_color(B_MENU_BACKGROUND_COLOR), ui_color(B_MENU_ITEM_TEXT_COLOR),
		10);
}
