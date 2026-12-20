/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "InfoView.h"

#include <grp.h>
#include <math.h>
#include <pwd.h>
#include <string.h>
#include <sys/stat.h>

#include <algorithm>

#include <DateTimeFormat.h>
#include <Font.h>
#include <fs_attr.h>
#include <InterfaceDefs.h>
#include <Mime.h>
#include <Node.h>
#include <NodeInfo.h>
#include <TypeConstants.h>

#include "Views.h"


static const char* const kPages[] = {"Information", "Permissions", "Attributes"};
static const float kTabHeight = 26;
static const float kRowHeight = 22;
static const float kSmallRowHeight = 17;
// the room the icon and the name take above the information
static const float kTitleHeight = 46;
// as much as is below the buttons on the other side of the window, so that both end level
static const float kBottomInset = 11;
static const float kLabelRight = 88;
// attribute names are longer than the other labels
static const float kNameRight = 134;


static BString
TimeString(time_t time)
{
	BString string;
	BDateTimeFormat().Format(string, time, B_LONG_DATE_FORMAT, B_MEDIUM_TIME_FORMAT);
	return string;
}


static BString
Rights(mode_t mode, mode_t read, mode_t write, mode_t execute)
{
	BString string;
	if ((mode & read) != 0)
		string << "read ";
	if ((mode & write) != 0)
		string << "write ";
	if ((mode & execute) != 0)
		string << "execute";
	if (string.IsEmpty())
		string = "none";
	return string.Trim();
}


InfoView::InfoView()
	:
	BView("info", B_WILL_DRAW | B_FULL_UPDATE_ON_RESIZE),
	fIcon(NULL),
	fPage(0)
{
	// without a width here, the width it has at the moment would be its minimum
	SetExplicitMinSize(BSize(200, 190));
	SetExplicitMaxSize(BSize(B_SIZE_UNLIMITED, B_SIZE_UNLIMITED));
	SetViewUIColor(B_PANEL_BACKGROUND_COLOR);
}


InfoView::~InfoView()
{
	delete fIcon;
}


void
InfoView::SetNode(const Node* node, off_t used)
{
	delete fIcon;
	fIcon = NodeIcon(node, B_LARGE_ICON);
	for (size_t i = 0; i < B_COUNT_OF(fPages); i++)
		fPages[i].clear();
	fName = "";
	if (node != NULL) {
		fName = node->name;
		BString path(node->Path());
		_ReadInformation(node, used);
		_ReadPermissions(path);
		_ReadAttributes(path);
	}
	Invalidate();
}


void
InfoView::_Add(std::vector<Row>& rows, const char* label, const char* value)
{
	Row row;
	row.label = label;
	row.value = value;
	rows.push_back(row);
}


void
InfoView::_ReadInformation(const Node* node, off_t used)
{
	std::vector<Row>& rows = fPages[0];
	BString size(SizeString(node->size));
	_Add(rows, "Size:", size);
	_Add(rows, "", BString() << Grouped(node->size) << " bytes");

	BString part;
	part.SetToFormat("%d%% of used space",
		static_cast<int>(node->size * 100 / std::max(used, off_t(1))));
	BString contents;
	if (node->folder)
		contents << Grouped(node->files) << (node->files == 1 ? " file, " : " files, ");
	contents << part;
	_Add(rows, "Contents:", contents);

	BString path(node->Path());
	BNode file(path);
	time_t time;
	if (file.GetCreationTime(&time) == B_OK)
		_Add(rows, "Created:", TimeString(time));
	if (file.GetModificationTime(&time) == B_OK)
		_Add(rows, "Modified:", TimeString(time));

	BString kind(node->folder ? "Folder" : "File");
	char type[B_MIME_TYPE_LENGTH];
	char description[B_MIME_TYPE_LENGTH];
	if (!node->folder && BNodeInfo(&file).GetType(type) == B_OK
		&& BMimeType(type).GetShortDescription(description) == B_OK) {
		kind = description;
	}
	_Add(rows, "Kind:", kind);

	BString location(path);
	location.Truncate(location.FindLast('/') + 1);
	_Add(rows, "Location:", location);
}


void
InfoView::_ReadPermissions(const char* path)
{
	struct stat info;
	if (stat(path, &info) != 0)
		return;
	std::vector<Row>& rows = fPages[1];
	struct passwd* user = getpwuid(info.st_uid);
	BString owner;
	if (user != NULL)
		owner = user->pw_name;
	else
		owner << static_cast<int32>(info.st_uid);
	struct group* entry = getgrgid(info.st_gid);
	BString group;
	if (entry != NULL)
		group = entry->gr_name;
	else
		group << static_cast<int32>(info.st_gid);
	_Add(rows, "Owner:", owner);
	_Add(rows, "can:", Rights(info.st_mode, S_IRUSR, S_IWUSR, S_IXUSR));
	_Add(rows, "Group:", group);
	_Add(rows, "can:", Rights(info.st_mode, S_IRGRP, S_IWGRP, S_IXGRP));
	_Add(rows, "Others:", Rights(info.st_mode, S_IROTH, S_IWOTH, S_IXOTH));
}


void
InfoView::_ReadAttributes(const char* path)
{
	std::vector<Row>& rows = fPages[2];
	BNode node(path);
	char name[B_ATTR_NAME_LENGTH];
	node.RewindAttrs();
	while (node.GetNextAttrName(name) == B_OK) {
		attr_info info;
		if (node.GetAttrInfo(name, &info) != B_OK)
			continue;
		BString value;
		if ((info.type == B_STRING_TYPE || info.type == B_MIME_STRING_TYPE)
			&& node.ReadAttrString(name, &value) == B_OK) {
			// shown as it is
		} else
			value = SizeString(info.size);
		_Add(rows, name, value);
	}
}


BRect
InfoView::_TabFrame(int32 index) const
{
	float width = (Bounds().Width() - 20) / B_COUNT_OF(kPages);
	float left = 10 + index * width;
	return BRect(left, 4, left + width - 2, 4 + kTabHeight);
}


void
InfoView::Draw(BRect update)
{
	rgb_color panel = ui_color(B_PANEL_BACKGROUND_COLOR);
	rgb_color text = ui_color(B_PANEL_TEXT_COLOR);
	rgb_color dim = Blend(text, panel, 0.4f);
	rgb_color page = Blend(panel, text, 0.06f);
	rgb_color line = Blend(panel, text, 0.18f);
	float width = Bounds().Width();

	BRect body(10, 4 + kTabHeight, width - 10, Bounds().bottom - kBottomInset);
	SetHighColor(page);
	FillRect(body);
	SetHighColor(line);
	StrokeRect(body);

	BFont font(be_plain_font);
	font.SetSize(11);
	SetFont(&font);
	for (int32 i = 0; i < static_cast<int32>(B_COUNT_OF(kPages)); i++) {
		BRect tab = _TabFrame(i);
		rgb_color fill = i == fPage ? page : panel;
		SetHighColor(fill);
		FillRect(tab);
		SetHighColor(line);
		StrokeRect(tab);
		if (i == fPage) {
			SetHighColor(page);
			StrokeLine(BPoint(tab.left + 1, tab.bottom), BPoint(tab.right - 1, tab.bottom));
		}
		SetLowColor(fill);
		SetHighColor(i == fPage ? text : dim);
		DrawString(kPages[i], BPoint(tab.left + (tab.Width() - font.StringWidth(kPages[i])) / 2,
			tab.top + 17));
	}

	SetLowColor(page);
	float y = body.top + 14;
	const std::vector<Row>& rows = fPages[fPage];
	// a low window drops the icon and name, which the header shows too, and packs the rows
	float room = body.bottom - y;
	bool title = fPage == 0 && !fName.IsEmpty()
		&& kTitleHeight + rows.size() * kRowHeight <= room;
	float rowHeight = kRowHeight;
	if (!title && !rows.empty())
		rowHeight = std::max(kSmallRowHeight, std::min(kRowHeight, floorf(room / rows.size())));
	if (title) {
		if (fIcon != NULL) {
			SetDrawingMode(B_OP_ALPHA);
			DrawBitmap(fIcon, BPoint(body.left + 14, y));
			SetDrawingMode(B_OP_COPY);
		}
		BFont bold(be_bold_font);
		bold.SetSize(15);
		SetFont(&bold);
		BString name(fName);
		bold.TruncateString(&name, B_TRUNCATE_MIDDLE, body.Width() - 70);
		SetHighColor(text);
		DrawString(name, BPoint(body.left + 56, y + 22));
		SetFont(&font);
		y += kTitleHeight;
	}

	float labelRight = fPage == 2 ? kNameRight : kLabelRight;
	if (fPage == 2 && rows.empty()) {
		SetHighColor(dim);
		DrawString("No attributes", BPoint(body.left + 14, y + 14));
	}
	for (size_t i = 0; i < rows.size() && y + kSmallRowHeight <= body.bottom; i++) {
		BString label(rows[i].label);
		font.TruncateString(&label, B_TRUNCATE_END, labelRight - 16);
		SetHighColor(dim);
		DrawString(label, BPoint(labelRight - font.StringWidth(label), y + 14));
		BString value(rows[i].value);
		font.TruncateString(&value, B_TRUNCATE_MIDDLE, body.right - labelRight - 14);
		SetHighColor(text);
		DrawString(value, BPoint(labelRight + 8, y + 14));
		y += rowHeight;
	}
}


void
InfoView::MouseDown(BPoint where)
{
	for (int32 i = 0; i < static_cast<int32>(B_COUNT_OF(kPages)); i++) {
		if (_TabFrame(i).Contains(where)) {
			fPage = i;
			Invalidate();
		}
	}
}
