/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "SearchJob.h"

#include <string.h>

#include <vector>

#include <Bitmap.h>
#include <Entry.h>
#include <Message.h>
#include <Node.h>
#include <OS.h>
#include <Path.h>
#include <Query.h>
#include <SupportDefs.h>
#include <Volume.h>
#include <VolumeRoster.h>

#include "HandbookIndex.h"
#include "LauncherActions.h"
#include "LauncherIcons.h"
#include "LauncherSearch.h"


SearchJob::SearchJob()
	:
	results(20)
{
	for (int32 i = 0; i < kGroupCount; i++)
		queries[i] = NULL;
}


SearchJob::~SearchJob()
{
	for (int32 i = 0; i < results.CountItems(); i++) {
		delete results.ItemAt(i)->icon;
		delete results.ItemAt(i);
	}
	for (int32 i = 0; i < kGroupCount; i++)
		delete queries[i];
}


bool
SearchJob::IsCancelled() const
{
	return atomic_get(latestGeneration) != generation;
}


static void
AddQueryResults(SearchJob* job, Group group, const char* predicate, int32 maxResults)
{
	if (!job->enabled[group])
		return;
	BVolume boot;
	BVolumeRoster().GetBootVolume(&boot);
	BQuery* query = new BQuery();
	query->SetVolume(&boot);
	query->SetPredicate(predicate);
	query->SetTarget(job->target); // live: B_QUERY_UPDATE reaches the window
	if (query->Fetch() != B_OK) {
		delete query;
		return;
	}
	job->queries[group] = query;
	entry_ref ref;
	int32 count = 0;
	int32 scanned = 0;
	while (count < maxResults && scanned++ < kMaxScannedPerGroup && !job->IsCancelled()
		&& query->GetNextRef(&ref) == B_OK) {
		BPath path(&ref);
		// skip what the user does not want to see
		if (IsHiddenResultPath(path.Path()))
			continue;
		BNode node(&ref);
		Result* result = new Result;
		result->group = group;
		result->action = -1;
		result->ref = ref;
		result->title = ref.name;
		result->icon = IconFor(ref);
		BString subtitle;
		if (group == kMail) {
			BString from;
			BString subject;
			node.ReadAttrString("MAIL:from", &from);
			node.ReadAttrString("MAIL:subject", &subject);
			if (subject.Length() > 0)
				result->title = subject;
			subtitle = from;
		} else if (group == kPeople) {
			BString email;
			node.ReadAttrString("META:email", &email);
			BString name;
			if (node.ReadAttrString("META:name", &name) == B_OK && name.Length() > 0)
				result->title = name;
			subtitle = PeopleSubtitle(email);
		} else {
			BPath parent;
			path.GetParent(&parent);
			subtitle = parent.Path();
		}
		result->subtitle = subtitle;
		job->results.AddItem(result);
		count++;
	}
}


// The pages of Haiku's User Guide that have the words in them. The text is the first lines
// around the words, so that the person sees if this is the page.
static void
AddHandbookResults(SearchJob* job)
{
	if (!job->enabled[kHandbook])
		return;
	std::vector<HandbookHit> hits;
	TheHandbookIndex().Search(job->text.String(), hits, kMaxPerGroup);
	for (size_t i = 0; i < hits.size() && !job->IsCancelled(); i++) {
		entry_ref ref;
		if (get_ref_for_path(hits[i].path.String(), &ref) != B_OK)
			continue;
		Result* result = new Result;
		result->group = kHandbook;
		result->action = -1;
		result->ref = ref;
		result->title = hits[i].title;
		result->subtitle = hits[i].snippet;
		result->icon = IconFor(ref);
		job->results.AddItem(result);
	}
}


int32
SearchThread(void* data)
{
	SearchJob* job = static_cast<SearchJob*>(data);
	BString escaped = EscapeQuery(job->text.String());

	const Group kQueryGroups[] = {kApps, kMail, kPeople, kFiles};
	for (size_t i = 0; i < sizeof(kQueryGroups) / sizeof(kQueryGroups[0]); i++) {
		if (job->IsCancelled())
			break;
		BString predicate = GroupPredicate(kQueryGroups[i], escaped.String());
		AddQueryResults(job, kQueryGroups[i], predicate.String(), kMaxPerGroup);
	}

	if (!job->IsCancelled())
		AddHandbookResults(job);

	// actions
	if (job->actionsEnabled && !job->IsCancelled()) {
		for (int32 i = 0; i < kActionCount; i++) {
			if (!ActionMatches(kActions[i], job->text.String()))
				continue;
			Result* result = new Result;
			result->group = kActionGroup;
			result->action = i;
			result->title = kActions[i].title;
			result->subtitle = kActions[i].subtitle;
			result->icon = IconForAction(kActions[i]);
			job->results.AddItem(result);
		}
	}

	BMessage done(kMsgSearchDone);
	done.AddPointer("job", job);
	if (job->target.SendMessage(&done) != B_OK)
		delete job;
	return 0;
}
