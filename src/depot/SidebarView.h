/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef SIDEBAR_VIEW_H
#define SIDEBAR_VIEW_H


#include <vector>

#include <String.h>
#include <View.h>


// The list on the left: Featured, All packages and Installed, each with how many it holds, and a
// line at the bottom saying when the list of packages came.
class SidebarView : public BView {
public:
								SidebarView();

			void				SetCounts(int32 featured, int32 all, int32 installed);
			void				SetFooter(const char* text);
			void				Select(int32 section);

	virtual	void				Draw(BRect updateRect);
	virtual	void				MouseDown(BPoint where);
	virtual	void				GetPreferredSize(float* width, float* height);

private:
			struct Row {
				const char*	label;
				int32		count;
			};

			BRect				_RowFrame(int32 index) const;

			Row					fRows[3];
			int32				fSelected;
			BString				fFooter;
};


#endif	// SIDEBAR_VIEW_H
