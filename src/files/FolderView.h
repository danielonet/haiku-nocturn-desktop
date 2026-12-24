/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */
#ifndef FOLDER_VIEW_H
#define FOLDER_VIEW_H


#include <vector>

#include <Bitmap.h>
#include <Entry.h>
#include <View.h>

#include "FolderListing.h"
#include "NocturneLog.h"


// The contents of one folder, as icons or as a list with columns. It reads the folder, sorts
// and filters it, keeps the selection and tells its window what the person did (open, trash,
// drop, selection changed) with messages.
class FolderView : public BView {
public:
	enum ViewMode {
		kIconMode,
		kListMode
	};

								FolderView();
	virtual						~FolderView();

	virtual	void				AttachedToWindow();
	virtual	void				Draw(BRect updateRect);
	virtual	void				FrameResized(float width, float height);
	virtual	void				ScrollTo(BPoint where);
	virtual	void				MouseDown(BPoint where);
	virtual	void				MouseMoved(BPoint where, uint32 transit,
									const BMessage* dragMessage);
	virtual	void				MouseUp(BPoint where);
	virtual	void				KeyDown(const char* bytes, int32 count);
	virtual	void				MessageReceived(BMessage* message);

			status_t			SetFolder(const entry_ref& folder);
			status_t			Reload();
			const entry_ref&	Folder() const;

			void				SetMode(ViewMode mode);
			ViewMode			Mode() const;
			void				SetSort(SortKey key);
			SortKey				Sort() const;
			void				SetShowHidden(bool show);
			bool				ShowHidden() const;
			void				SetFilter(const char* text);

			int32				CountItems() const;
			int32				CountSelected() const;
			off_t				SelectedBytes() const;
			void				SelectAll();
			void				SelectName(const char* name);
			bool				SelectedRefs(BMessage* into) const;
			bool				FirstSelected(FileItem& item) const;

private:
			void				_Rebuild();
			void				_ClearIcons();
			BBitmap*			_IconFor(int32 index);
			int32				_Columns() const;
			BRect				_ItemFrame(int32 index) const;
			int32				_IndexAt(BPoint where) const;
			float				_ContentHeight() const;
			void				_UpdateScrollBar();
			void				_ScrollToItem(int32 index);
			void				_DrawIconItem(int32 index, BRect frame);
			void				_DrawListItem(int32 index, BRect frame);
			void				_DrawHeader(BRect bounds);
			void				_ColumnEdges(float& sizeLeft, float& modifiedLeft,
									float& typeLeft) const;
			void				_Select(int32 index, bool extend, bool toggle);
			void				_SelectOnly(int32 index);
			void				_Changed();
			void				_StartDrag(BPoint where);
			void				_ShowMenu(BPoint where);
			void				_Open();
			void				_TypeAhead(const char* bytes, int32 count);

			entry_ref			fFolder;
			std::vector<FileItem>	fAll;
			std::vector<FileItem>	fItems;
			std::vector<bool>	fSelected;
			std::vector<BBitmap*>	fIcons;
			ViewMode			fMode;
			SortKey				fSort;
			bool				fReverse;
			bool				fShowHidden;
			BString				fFilter;
			int32				fAnchor;
			int32				fPressedIndex;
			BPoint				fPressedAt;
			bool				fDragging;
			BString				fTyped;
			bigtime_t			fTypedAt;
};


#endif	// FOLDER_VIEW_H
