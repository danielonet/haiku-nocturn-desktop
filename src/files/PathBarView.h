/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef PATH_BAR_VIEW_H
#define PATH_BAR_VIEW_H


#include <vector>

#include <String.h>
#include <TextControl.h>
#include <View.h>

#include "NocturneLog.h"


// The bar above the files: back, forward and up, the folder as a trail of names that can be
// clicked, the choice between icons and list, and the search field.
class PathBarView : public BView {
public:
								PathBarView();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				MouseDown(BPoint where);

			void				SetPath(const char* path);
			void				SetState(bool canBack, bool canForward, bool listMode);
			void				ClearSearch();
			const char*			SearchText() const;

private:
	enum Button {
		kBackButton,
		kForwardButton,
		kUpButton,
		kIconModeButton,
		kListModeButton,
		kButtonCount
	};

			void				_Layout();
			void				_DrawButton(Button button, bool enabled, bool active);
			void				_DrawTrail(BRect area);
			BString				_LabelFor(size_t part, const std::vector<BString>& parts) const;

			BRect				fButtons[kButtonCount];
			BRect				fTrail;
			BRect				fSearchIcon;
			std::vector<BRect>	fSegments;
			std::vector<BString>	fSegmentPaths;
			BString				fPath;
			bool				fCanBack;
			bool				fCanForward;
			bool				fListMode;
			BTextControl*		fSearch;
};


#endif	// PATH_BAR_VIEW_H
