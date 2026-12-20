/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef INFO_VIEW_H
#define INFO_VIEW_H


// What is known about one folder or file, on three pages: information, permissions and
// attributes. It only shows them; changing them stays with Tracker.

#include <vector>

#include <Bitmap.h>
#include <String.h>
#include <View.h>

#include "Scanner.h"


class InfoView : public BView {
public:
								InfoView();
	virtual						~InfoView();

	virtual	void				Draw(BRect update);
	virtual	void				MouseDown(BPoint where);

			// "used" is the used space of the disk the item is on
			void				SetNode(const Node* node, off_t used);

private:
			struct Row {
				BString			label;
				BString			value;
			};

			void				_ReadInformation(const Node* node, off_t used);
			void				_ReadPermissions(const char* path);
			void				_ReadAttributes(const char* path);
	static	void				_Add(std::vector<Row>& rows, const char* label,
									const char* value);
			BRect				_TabFrame(int32 index) const;

			std::vector<Row>	fPages[3];
			BString				fName;
			BBitmap*			fIcon;
			int32				fPage;
};


#endif	// INFO_VIEW_H
