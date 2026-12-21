/*
 * Copyright 2026, Nocturne contributors. All rights reserved.
 * Distributed under the terms of the MIT License.
 */


#include "LauncherSearch.h"

#include <string.h>


BString
EscapeQuery(const char* text)
{
	BString escaped;
	for (const char* p = text; *p != '\0'; p++) {
		if (*p == '"' || *p == '\\')
			escaped << '\\';
		escaped << *p;
	}
	return escaped;
}


BString
GroupPredicate(Group group, const char* escaped)
{
	BString predicate;
	switch (group) {
		case kApps:
			predicate << "(name==\"*" << escaped
				<< "*\")&&(BEOS:TYPE==\"application/x-vnd.Be-elfexecutable\")";
			break;
		case kMail:
			predicate << "((MAIL:subject==\"*" << escaped << "*\")||(MAIL:from==\"*" << escaped
				<< "*\"))";
			break;
		case kPeople:
			predicate << "((META:name==\"*" << escaped << "*\")||(META:email==\"*" << escaped
				<< "*\"))";
			break;
		case kFiles:
			// files by name (apps and mail are already in their groups)
			predicate << "(name==\"*" << escaped
				<< "*\")&&(BEOS:TYPE!=\"application/x-vnd.Be-elfexecutable\")"
					"&&(BEOS:TYPE!=\"text/x-email\")";
			break;
		default:
			break;
	}
	return predicate;
}


bool
IsHiddenResultPath(const char* path)
{
	return strstr(path, "/Trash/") != NULL || strncmp(path, "/boot/system/packages/", 22) == 0;
}


BString
PeopleSubtitle(const BString& email)
{
	BString subtitle = "People file";
	if (email.Length() > 0)
		subtitle << " \xC2\xB7 " << email;
	return subtitle;
}
