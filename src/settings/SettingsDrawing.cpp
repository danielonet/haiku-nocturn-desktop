/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SettingsDrawing.h"

#include <math.h>


void
DrawPageGlyph(BView* view, int32 page, BRect box, rgb_color color)
{
	BPoint center((box.left + box.right) / 2, (box.top + box.bottom) / 2);
	view->SetHighColor(color);
	view->SetPenSize(1.4f);
	switch (page) {
		case 0:
			view->StrokeEllipse(center, 7, 7);
			view->FillEllipse(BPoint(center.x - 3, center.y - 2), 1.3f, 1.3f);
			view->FillEllipse(BPoint(center.x + 2, center.y - 3), 1.3f, 1.3f);
			view->FillEllipse(BPoint(center.x + 3, center.y + 2), 1.3f, 1.3f);
			break;
		case 1:
			view->StrokeRoundRect(box.InsetByCopy(1, 1), 2, 2);
			view->StrokeLine(BPoint(box.left + 6, box.top + 1),
				BPoint(box.left + 6, box.bottom - 1));
			view->StrokeLine(BPoint(box.left + 6, box.top + 7), BPoint(box.right - 1, box.top + 7));
			break;
		case 2:
			view->StrokeRoundRect(box.InsetByCopy(1, 2), 2, 2);
			view->FillTriangle(BPoint(box.left + 3, box.bottom - 3),
				BPoint(box.left + 7, box.top + 7), BPoint(box.left + 11, box.bottom - 3));
			view->FillEllipse(BPoint(box.right - 4, box.top + 6), 1.5f, 1.5f);
			break;
		case 3:
			view->StrokeEllipse(center, 3.5f, 3.5f);
			for (int32 i = 0; i < 8; i++) {
				float angle = i * 3.14159f / 4;
				view->StrokeLine(
					BPoint(center.x + cosf(angle) * 5.5f, center.y + sinf(angle) * 5.5f),
					BPoint(center.x + cosf(angle) * 8, center.y + sinf(angle) * 8));
			}
			break;
		case 4:
			view->StrokeTriangle(BPoint(center.x, box.top), BPoint(box.right - 3, box.bottom - 3),
				BPoint(box.left + 3, box.bottom - 3));
			view->StrokeLine(BPoint(box.left + 1, box.bottom), BPoint(box.right - 1, box.bottom));
			break;
		case 5:
			view->StrokeRoundRect(BRect(box.left + 1, box.top + 2, box.right - 1, box.bottom - 5),
				2, 2);
			view->StrokeLine(BPoint(center.x, box.bottom - 5), BPoint(center.x, box.bottom - 1));
			view->StrokeLine(BPoint(center.x - 3, box.bottom - 1),
				BPoint(center.x + 3, box.bottom - 1));
			break;
		case 6:
			for (int32 row = 0; row < 3; row++) {
				for (int32 column = 0; column < 3; column++) {
					view->FillEllipse(BPoint(center.x - 5 + column * 5, center.y - 5 + row * 5),
						1.4f, 1.4f);
				}
			}
			break;
		default:
			view->StrokeArc(center, 6, 6, 60, 280);
			view->FillTriangle(BPoint(center.x + 2, center.y - 9),
				BPoint(center.x + 2, center.y - 3), BPoint(center.x + 7, center.y - 6));
			break;
	}
	view->SetPenSize(1);
}
