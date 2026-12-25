/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "HandbookTextView.h"

#include <Cursor.h>
#include <Message.h>


HandbookTextView::HandbookTextView(const BMessenger& target)
	:
	BTextView("handbook text", B_WILL_DRAW | B_FRAME_EVENTS),
	fTarget(target),
	fOverLink(false)
{
	MakeEditable(false);
	MakeSelectable(true);
	SetStylable(true);
	SetWordWrap(true);
}


void
HandbookTextView::ClearLinks()
{
	fLinks.clear();
}


void
HandbookTextView::AddLink(int32 start, int32 end, const char* target)
{
	Link link;
	link.start = start;
	link.end = end;
	link.target = target;
	fLinks.push_back(link);
}


const HandbookTextView::Link*
HandbookTextView::_LinkAt(BPoint where) const
{
	// a point below the last line gives the end of the text: not a link
	if (!Bounds().Contains(where) || where.y > TextHeight(0, TextLength()) + TextRect().top)
		return NULL;
	int32 offset = OffsetAt(where);
	for (size_t i = 0; i < fLinks.size(); i++) {
		if (offset >= fLinks[i].start && offset < fLinks[i].end)
			return &fLinks[i];
	}
	return NULL;
}


void
HandbookTextView::MouseDown(BPoint where)
{
	const Link* link = _LinkAt(where);
	if (link == NULL) {
		BTextView::MouseDown(where);
		return;
	}
	BMessage message(kMsgHandbookLink);
	message.AddString("target", link->target);
	fTarget.SendMessage(&message);
}


void
HandbookTextView::MouseMoved(BPoint where, uint32 transit, const BMessage* dragMessage)
{
	bool overLink = transit != B_EXITED_VIEW && _LinkAt(where) != NULL;
	if (overLink != fOverLink) {
		fOverLink = overLink;
		BCursor cursor(overLink ? B_CURSOR_ID_FOLLOW_LINK : B_CURSOR_ID_I_BEAM);
		SetViewCursor(&cursor);
	}
	BTextView::MouseMoved(where, transit, dragMessage);
}
