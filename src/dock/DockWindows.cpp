/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "DockWindows.h"

#include <set>
#include <stdlib.h>
#include <string.h>
#include <vector>

#include <Entry.h>
#include <InterfaceDefs.h>
#include <Message.h>
#include <Messenger.h>
#include <Roster.h>
#include <String.h>
#include <SupportDefs.h>
#include <Window.h>
#include <WindowInfo.h>
#include <WindowPrivate.h>

#include "DockDefs.h"


// The titled, normal windows of other apps, as the Deskbar's window list shows them.
std::vector<WindowEntry>
ListWindows(team_id ownTeam)
{
	std::vector<WindowEntry> windows;
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return windows;

	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		bool listed = info->team != ownTeam && info->feel == B_NORMAL_WINDOW_FEEL
			&& (info->show_hide_level <= 0 || info->is_mini) && info->name[0] != '\0';
		if (listed) {
			WindowEntry entry;
			entry.token = tokens[i];
			entry.team = info->team;
			entry.name = info->name;
			entry.workspaces = info->workspaces;
			entry.minimized = info->is_mini;
			entry.zoomable = (info->flags & B_NOT_ZOOMABLE) == 0;
			float border = info->border_size;
			entry.frame.Set(info->window_left - border, info->window_top - border,
				info->window_right + border, info->window_bottom + border);
			windows.push_back(entry);
		}
		free(info);
	}
	free(tokens);
	return windows;
}


bool
HasOwnTile(const std::vector<WindowEntry>& windows, size_t index)
{
	if (windows[index].zoomable)
		return true;
	for (size_t i = 0; i < windows.size(); i++) {
		if (i != index && windows[i].team == windows[index].team && windows[i].zoomable)
			return false;
	}
	return true;
}


// True when one of the windows belongs to the app with the signature.
bool
HasWindowOf(const std::vector<WindowEntry>& windows, const BString& signature)
{
	for (size_t i = 0; i < windows.size(); i++) {
		app_info info;
		if (be_roster->GetRunningAppInfo(windows[i].team, &info) == B_OK
			&& signature == info.signature)
			return true;
	}
	return false;
}


// True while the screen saver covers the screen. A copy of the screen taken then is a picture
// of the saver, which stays on the bars after it has gone.
bool
ScreenSaverShown(team_id ownTeam)
{
	bool shown = false;
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return false;

	for (int32 i = 0; i < count && !shown; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		shown = info->team != ownTeam && info->feel == kWindowScreenFeel
			&& info->show_hide_level <= 0;
		free(info);
	}
	free(tokens);
	return shown;
}


// True when the mouse pointer is inside the rectangle (in screen coordinates). A copy of the
// screen taken then can have the pointer in it, which stays on the bar as a ghost.
bool
MouseInside(BRect frame)
{
	BPoint where;
	uint32 buttons;
	get_mouse(&where, &buttons);
	return frame.Contains(where);
}


// Describes the workspace and the windows of other apps that are on screen behind the dock, and
// where they are. It differs from an earlier one when what the dock copied from the desktop is
// out of date: each workspace can have its own wallpaper.
BString
BehindSignature(team_id ownTeam, BRect dockRect)
{
	BString signature;
	signature << "workspace " << current_workspace() << "\n";
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return signature;

	uint32 workspace = 1UL << current_workspace();
	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		BRect frame(info->window_left, info->window_top, info->window_right,
			info->window_bottom);
		if (info->team != ownTeam && info->show_hide_level <= 0 && !info->is_mini
			&& (info->workspaces & workspace) != 0 && frame.Intersects(dockRect)) {
			signature << tokens[i] << ":" << frame.left << "," << frame.top << ","
				<< frame.right << "," << frame.bottom << "\n";
		}
		free(info);
	}
	free(tokens);
	return signature;
}


// True when a window of another app that is on screen now reaches into the rectangle where the
// dock sits while it is shown.
bool
WindowCovers(team_id ownTeam, BRect dockRect)
{
	std::vector<WindowEntry> windows = ListWindows(ownTeam);
	uint32 workspace = 1UL << current_workspace();
	for (size_t i = 0; i < windows.size(); i++) {
		const WindowEntry& window = windows[i];
		if (window.minimized || (window.workspaces & workspace) == 0)
			continue;
		if (window.frame.Intersects(dockRect))
			return true;
	}
	return false;
}


BString
AppNameForTeam(team_id team)
{
	app_info info;
	if (be_roster->GetRunningAppInfo(team, &info) == B_OK) {
		BEntry entry(&info.ref);
		char name[B_FILE_NAME_LENGTH];
		if (entry.GetName(name) == B_OK)
			return BString(name);
	}
	return BString("Unknown");
}


// Windows that open with their lower edge under the dock are moved clear of it, and windows
// whose tab is under the top bar are moved down at any time. After it has opened, a window may
// be dragged or resized down behind the dock: moving it back there fought the user's drag and
// made the resize handle unusable. Nothing in Haiku lets a window ask for a reserved edge, so
// the dock looks at the window list. A window too tall for the room between the two bars is
// moved up only as far as the top bar allows.
void
KeepWindowsClearOfBars(team_id ownTeam)
{
	int32 count = 0;
	int32* tokens = get_token_list(-1, &count);
	if (tokens == NULL)
		return;

	// the windows seen by the previous pass; tokens of closed windows drop out
	static std::set<int32> sKnownTokens;
	std::set<int32> currentTokens(tokens, tokens + count);

	// the dock's own frame, as the window server has it, also when the dock is hidden
	BRect dockFrame;
	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		if (info->team == ownTeam && strcmp(info->name, "Nocturne Dock") == 0 && !info->is_mini) {
			dockFrame.Set(
				info->window_left, info->window_top, info->window_right, info->window_bottom);
		}
		free(info);
	}

	for (int32 i = 0; i < count; i++) {
		client_window_info* info = get_window_info(tokens[i]);
		if (info == NULL)
			continue;
		bool movable = (info->flags & B_NOT_MOVABLE) == 0;
		bool visible = info->show_hide_level <= 0 && !info->is_mini;
		bool ours = info->team == ownTeam || info->feel == B_FLOATING_ALL_WINDOW_FEEL;
		if (!movable || !visible || ours) {
			free(info);
			continue;
		}

		float tabHeight = info->tab_height > 0 ? info->tab_height : 0;
		BRect frame(info->window_left, info->window_top, info->window_right, info->window_bottom);
		float tabTop = frame.top - info->border_size - tabHeight;
		float bottom = frame.bottom + info->border_size;
		float offset = 0;

		bool opened = sKnownTokens.find(tokens[i]) == sKnownTokens.end();

		if (opened && dockFrame.IsValid() && bottom > dockFrame.top
			&& frame.left - info->border_size < dockFrame.right
			&& frame.right + info->border_size > dockFrame.left) {
			offset = dockFrame.top - bottom;
		}
		// the top bar wins when both cannot be satisfied; windows without a tab are left to
		// their application
		if (tabHeight > 0 && tabTop + offset < kTopBarHeight)
			offset = kTopBarHeight - tabTop;

		if (offset != 0) {
			frame.OffsetBy(0, offset);

			// the same message as "hey <app> set Frame of Window <name> to <rect>"
			BMessage move(B_SET_PROPERTY);
			move.AddRect("data", frame);
			move.AddSpecifier("Frame");
			move.AddSpecifier("Window", info->name);
			BMessenger(NULL, info->team).SendMessage(&move);
		}
		free(info);
	}
	sKnownTokens.swap(currentTokens);
	free(tokens);
}


BString
WindowSignature(const std::vector<WindowEntry>& windows, int32 desktop)
{
	BString signature;
	signature << "desktop " << desktop << "\n";
	for (size_t i = 0; i < windows.size(); i++) {
		signature << windows[i].token << (windows[i].minimized ? "m" : "") << "@"
				  << windows[i].workspaces << ":" << windows[i].name << "\n";
	}
	return signature;
}


BString
WindowSignature(const std::vector<WindowEntry>& windows)
{
	return WindowSignature(windows, current_workspace());
}


std::vector<WindowEntry>
WindowsOnDesktop(const std::vector<WindowEntry>& windows, int32 desktop)
{
	std::vector<WindowEntry> here;
	uint32 mask = 1UL << desktop;
	for (size_t i = 0; i < windows.size(); i++) {
		if ((windows[i].workspaces & mask) != 0)
			here.push_back(windows[i]);
	}
	return here;
}


std::vector<WindowEntry>
WindowsOnDesktop(const std::vector<WindowEntry>& windows)
{
	return WindowsOnDesktop(windows, current_workspace());
}
