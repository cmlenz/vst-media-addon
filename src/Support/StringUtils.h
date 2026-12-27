// StringUtils.h

#ifndef __StringUtils_H__
#define __StringUtils_H__

// Support Kit
#include <String.h>

// -------------------------------------------------------- //
// Simple helper functions that come in handy when doing
// using BString objects
// -------------------------------------------------------- //

void trim_string(BString &string);

// -------------------------------------------------------- //
// Inline Definitions
// -------------------------------------------------------- //

// This function will remove space characters at beginning and
// end of the string
inline void trim_string(
	BString &string) {

	int32 start, end;
	char letter = string[0];

	// remove leading space chars
	start = 0;
	end = start - 1;
	do {
		end++;
		letter = string[end];
	} while (letter == ' ');
	if (end > start) {
		string.Remove(start, end - start);
	}

	// remove space chars at end
	start = string.CountChars();
	end = start - 1;
	do {
		start--;
		letter = string[start];
	} while (letter == ' ');
	if (start < end) {
		string.Remove(start + 1, end - start);
	}
}

#endif /* _StringUtils_h */
