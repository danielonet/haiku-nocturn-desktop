/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef HANDBOOK_TEXT_VIEW_H
#define HANDBOOK_TEXT_VIEW_H


#include <vector>

#include <Messenger.h>
#include <String.h>
#include <TextView.h>


enum {
	kMsgHandbookLink = 'hblk'
};


// The text of a User Guide page. It is read only; the links in it answer a click by sending
// kMsgHandbookLink, with the address in "target", to the window.
class HandbookTextView : public BTextView {
public:
								HandbookTextView(const BMessenger& target);

			void				ClearLinks();
			void				AddLink(int32 start, int32 end, const char* target);

	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);

private:
			struct Link {
				int32 start;
				int32 end;
				BString target;
			};

			const Link*			_LinkAt(BPoint where) const;

			BMessenger			fTarget;
			std::vector<Link>	fLinks;
			bool				fOverLink;
};


#endif	// HANDBOOK_TEXT_VIEW_H
