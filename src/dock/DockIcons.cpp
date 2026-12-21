/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockIcons.h"

#include <algorithm>

#include <AppFileInfo.h>
#include <Bitmap.h>
#include <Entry.h>
#include <File.h>
#include <GradientLinear.h>
#include <GraphicsDefs.h>
#include <InterfaceDefs.h>
#include <MimeType.h>
#include <NodeInfo.h>
#include <Roster.h>
#include <Shape.h>
#include <String.h>
#include <SupportDefs.h>
#include <View.h>

#include "DockDefs.h"
#include "NocturneSystemIcons.h"


using namespace Nocturne;


// One polygon of the Downloads icon. The points are in the 64 by 64 grid of the design icon
// (design/icons/32/downloads-folder.svg) and are scaled to the bitmap.
static void
DrawDownloadsShape(BView* view, const float (*points)[2], int32 count, float scale,
	rgb_color color, bool outline)
{
	BPoint polygon[16];
	for (int32 i = 0; i < count && i < 16; i++)
		polygon[i].Set(points[i][0] * scale, points[i][1] * scale);
	view->SetHighColor(color);
	if (outline) {
		view->SetPenSize(std::max(1.0f, 4 * scale));
		view->StrokePolygon(polygon, count);
	} else
		view->FillPolygon(polygon, count);
}


// The Downloads folder as in the design: an open folder with papers, a blue box in front and a
// green arrow pointing down. Drawn here because Haiku has no special icon for it. The gradients
// of the design icon are flat colors here.
BBitmap*
DownloadsIcon(int32 size)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32, true);
	BView* view = new BView(icon->Bounds(), "icon", B_FOLLOW_NONE, B_WILL_DRAW);
	icon->AddChild(view);
	icon->Lock();
	view->SetHighColor(0, 0, 0, 0);
	view->SetDrawingMode(B_OP_COPY);
	view->FillRect(icon->Bounds());
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->SetLineMode(B_ROUND_CAP, B_ROUND_JOIN);

	float scale = size / 64.0f;
	const rgb_color kOutline = {10, 10, 12, 255};
	static const float kShadow[][2] = {{42, 61}, {48, 61}, {52, 57}, {56, 57}, {62, 51}, {48, 47}};
	static const float kFolderOutline[][2] = {{3, 15}, {13, 41}, {42, 59}, {60, 12}, {48, 10},
		{44, 12}, {26, 8}, {24, 13}, {16, 11}, {16, 19}};
	static const float kBack[][2] = {{26, 8}, {14, 41}, {42, 58}, {60, 12}, {48, 10}, {44, 12}};
	static const float kPaper[][2] = {{16, 11}, {16, 41}, {42, 57}, {49, 22}};
	static const float kPaperEdge[][2] = {{16, 11}, {49, 22}, {42, 57}, {52, 20}};
	static const float kFront[][2] = {{3, 15}, {13, 41}, {42, 59}, {38, 30}};
	static const float kFrontFold[][2] = {{3, 15}, {38, 30}, {42, 59}, {40.5, 28}};
	static const float kBox[][2] = {{2, 38}, {2, 58}, {22, 58}, {22, 38}};
	static const float kLabel[][2] = {{4, 38}, {4, 47}, {19, 48}, {19, 38}};
	static const float kFoot[][2] = {{4, 58}, {4, 52}, {5, 50}, {17, 50}, {18, 52}, {18, 58},
		{12, 58}, {12, 53}, {8, 53}, {8, 58}};
	static const float kArrow[][2] = {{14, 36}, {14, 46}, {24, 46}, {21, 43}, {26, 38}, {22, 34},
		{17, 39}};

	DrawDownloadsShape(view, kShadow, 6, scale, (rgb_color){0, 0, 0, 100}, false);
	DrawDownloadsShape(view, kFolderOutline, 10, scale, kOutline, true);
	DrawDownloadsShape(view, kBack, 6, scale, (rgb_color){216, 112, 34, 255}, false);
	DrawDownloadsShape(view, kPaper, 4, scale, (rgb_color){222, 222, 222, 255}, false);
	DrawDownloadsShape(view, kPaperEdge, 4, scale, (rgb_color){112, 112, 112, 255}, false);
	DrawDownloadsShape(view, kFront, 4, scale, (rgb_color){248, 187, 79, 255}, false);
	DrawDownloadsShape(view, kFrontFold, 4, scale, (rgb_color){160, 61, 3, 255}, false);
	DrawDownloadsShape(view, kBox, 4, scale, kOutline, true);
	DrawDownloadsShape(view, kBox, 4, scale, (rgb_color){64, 52, 220, 255}, false);
	DrawDownloadsShape(view, kLabel, 4, scale, (rgb_color){241, 241, 241, 255}, false);
	DrawDownloadsShape(view, kFoot, 10, scale, (rgb_color){176, 176, 176, 255}, false);
	DrawDownloadsShape(view, kArrow, 7, scale, kOutline, true);
	DrawDownloadsShape(view, kArrow, 7, scale, (rgb_color){94, 226, 80, 255}, false);

	view->Sync();
	icon->Unlock();
	icon->RemoveChild(view);
	delete view;
	return icon;
}


BString
BrowserSignature()
{
	entry_ref ref;
	if (be_roster->FindApp(kFirefoxSignature, &ref) == B_OK)
		return kFirefoxSignature;
	return kWebPositiveSignature;
}


// Raises the color and the light of every pixel in place, keeping each pixel's own transparency.
// Only the icon under the mouse is treated, see LitCopy().
void
BoostBitmap(BBitmap* bitmap, float saturation, float brightness)
{
	if (bitmap == NULL || bitmap->ColorSpace() != B_RGBA32)
		return;
	uint8* bits = static_cast<uint8*>(bitmap->Bits());
	int32 length = bitmap->BitsLength();
	for (int32 i = 0; i + 3 < length; i += 4) {
		if (bits[i + 3] == 0)
			continue;
		float blue = bits[i];
		float green = bits[i + 1];
		float red = bits[i + 2];
		float luma = 0.299f * red + 0.587f * green + 0.114f * blue;
		blue = (luma + (blue - luma) * saturation) * brightness;
		green = (luma + (green - luma) * saturation) * brightness;
		red = (luma + (red - luma) * saturation) * brightness;
		bits[i] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, blue)));
		bits[i + 1] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, green)));
		bits[i + 2] = static_cast<uint8>(std::max(0.0f, std::min(255.0f, red)));
	}
}


// A brighter copy of an icon, for the one under the mouse.
BBitmap*
LitCopy(const BBitmap* icon)
{
	BBitmap* copy = new BBitmap(icon);
	BoostBitmap(copy, 1.35f, 1.3f);
	return copy;
}


BBitmap*
IconForRef(const entry_ref& ref, int32 size)
{
	// Haiku's own programs are drawn in the Nocturne style
	BBitmap* systemIcon = Nocturne::SystemIconFor(ref, size);
	if (systemIcon != NULL)
		return systemIcon;

	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);

	// Applications inside a package have no icon attribute, only the icon in their
	// resources, and Tracker would answer with the generic application icon.
	BFile file(&ref, B_READ_ONLY);
	BAppFileInfo appFileInfo(&file);
	if (file.InitCheck() == B_OK
		&& appFileInfo.GetIcon(icon, static_cast<icon_size>(size)) == B_OK) {
		return icon;
	}

	if (BNodeInfo::GetTrackerIcon(&ref, icon, static_cast<icon_size>(size)) == B_OK)
		return icon;

	// The item may be missing or have no icon of its own: show the icon of
	// its kind, a folder or an application, instead of a letter tile.
	BEntry entry(&ref, true);
	const char* type = entry.IsDirectory() ? "application/x-vnd.Be-directory"
										   : "application/x-vnd.Be-elfexecutable";
	BMimeType mimeType(type);
	if (mimeType.GetIcon(icon, static_cast<icon_size>(size)) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


// The icon of a folder window: Tracker's own icon is a dog, and the window is a folder.
BBitmap*
FolderIcon(int32 size)
{
	BBitmap* icon = new BBitmap(BRect(0, 0, size - 1, size - 1), B_RGBA32);
	BMimeType mimeType("application/x-vnd.Be-directory");
	if (mimeType.GetIcon(icon, static_cast<icon_size>(size)) == B_OK)
		return icon;
	delete icon;
	return NULL;
}


void
DrawLeaf(BView* view, BPoint at, float size, rgb_color color)
{
	// The Nocturne leaf as in the icon set: a filled leaf with a light-to-dark
	// gradient, a vein and a short stem.
	float scale = size / 24.0f;
	BShape shape;
	shape.MoveTo(BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.BezierTo(BPoint(at.x + 5 * scale, at.y + 11 * scale),
		BPoint(at.x + 11 * scale, at.y + 5 * scale), BPoint(at.x + 20 * scale, at.y + 4 * scale));
	shape.BezierTo(BPoint(at.x + 19 * scale, at.y + 13 * scale),
		BPoint(at.x + 13 * scale, at.y + 19 * scale), BPoint(at.x + 5 * scale, at.y + 20 * scale));
	shape.Close();

	BGradientLinear gradient;
	rgb_color light = color;
	light.red = color.red + (255 - color.red) * 6 / 10;
	light.green = color.green + (255 - color.green) * 6 / 10;
	light.blue = color.blue + (255 - color.blue) * 6 / 10;
	gradient.AddColor(light, 0);
	gradient.AddColor(color, 255);
	gradient.SetStart(BPoint(at.x + 20 * scale, at.y + 4 * scale));
	gradient.SetEnd(BPoint(at.x + 5 * scale, at.y + 20 * scale));

	view->SetViewColor(B_TRANSPARENT_COLOR);
	view->SetDrawingMode(B_OP_ALPHA);
	view->SetBlendingMode(B_PIXEL_ALPHA, B_ALPHA_OVERLAY);
	view->MovePenTo(B_ORIGIN);
	view->FillShape(&shape, gradient);

	view->SetHighColor(tint_color(color, B_DARKEN_3_TINT));
	view->SetPenSize(1.4f * scale < 1 ? 1 : 1.4f * scale);
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 16 * scale, at.y + 8 * scale));
	view->StrokeLine(BPoint(at.x + 6 * scale, at.y + 19 * scale),
		BPoint(at.x + 3 * scale, at.y + 22 * scale));
	view->SetDrawingMode(B_OP_COPY);
}
