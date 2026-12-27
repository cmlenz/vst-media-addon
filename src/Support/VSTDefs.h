// VSTDefs.h
// * PURPOSE
//
// * HISTORY
//   c.lenz		04feb00		Begun
//

#ifndef __VSTDefs_H__
#define __VSTDefs_H__

#include <SupportDefs.h>

struct AEffect;
struct VstEvent;
struct flavor_info;

struct VSTParameterChangedMessage {
	int32 id;
	float value;
};

struct VSTMidiReceivedMessage {
	uchar		bytes[3];
	bigtime_t	time;
};

namespace VSTDefs {

	// Messages -----------------------------------------

	const uint32 VST_message_base = 0x60000000;

	enum {

		VST_EDITOR_CLOSED = VST_message_base,

		VST_START_EDITOR,

		VST_IDLE_EDITOR,

		VST_UPDATE_DISPLAY,

		VST_UPDATE_VU,

		VST_SET_VU_RATE,

		VST_IO_CHANGED,

		VST_PARAMETER_CHANGED,

		VST_NEEDS_IDLE,

		VST_WANTS_MIDI,

		VST_MIDI_RECEIVED
	};

	// Constants ----------------------------------------

	const uint32 VST_PARAMETER_NAME_LENGTH	= 64;

	const uint32 VST_PARAMETER_UNIT_LENGTH	= 8;

	const uint32 VST_VENDOR_STRING_LENGTH	= 64;

	const size_t VST_PRODUCT_STRING_LENGTH	= 64;
};

#endif /* __VSTDefs_H__ */
