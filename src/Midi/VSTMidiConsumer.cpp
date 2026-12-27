// VSTMidiConsumer.cpp

#include "VSTMidiConsumer.h"

#include "AudioMaster.h"
#include "VSTDefs.h"
#include "VSTIcons.h"
#include "VSTPlugin.h"

// VST SDK
#include "AEffect.h"

// Interface Kit
#include <Bitmap.h>
// Media Kit
#include <TimedEventQueue.h>
// Storage Kit
#include <Mime.h>
// Support Kit
#include <Debug.h>

#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_OPERATION(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

VSTMidiConsumer::VSTMidiConsumer(
	const char *name,
	AEffect *effect,
	long category,
	media_node_id nodeID)
	: BMidiLocalConsumer(name),
	  m_effect(effect) {
	D_ALLOC(("VSTMidiConsumer::VSTMidiConsumer(%s)\n", name));

	if (Register() != B_OK) {
		D_ALLOC((" -> could not register with midi roster !\n"));
	}

	// load cursor from resources
	BBitmap *largeIcon = new BBitmap(BRect(0.0, 0.0, B_LARGE_ICON - 1.0,
										   B_LARGE_ICON - 1.0), B_CMAP8);
	BBitmap *miniIcon = new BBitmap(BRect(0.0, 0.0, B_MINI_ICON - 1.0,
										   B_MINI_ICON - 1.0), B_CMAP8);

	switch (category) {
		case kPlugCategSynth: {
			largeIcon->SetBits(VST_SYNTH_ICON_LARGE, 1024, 0, B_CMAP8);
			miniIcon->SetBits(VST_SYNTH_ICON_MINI, 256, 0, B_CMAP8);
			break;
		}
		default: {
			largeIcon->SetBits(VST_EFFECT_ICON_LARGE, 1024, 0, B_CMAP8);
			miniIcon->SetBits(VST_EFFECT_ICON_MINI, 256, 0, B_CMAP8);
		}
	}

	BMessage message;
	if (GetProperties(&message) == B_OK) {
		message.AddData("be:large_icon", 'ICON', largeIcon->Bits(),
						largeIcon->BitsLength());
		message.AddData("be:mini_icon", 'MICN', miniIcon->Bits(),
						miniIcon->BitsLength());
		message.AddInt32("be:media_node_id", nodeID);
		SetProperties(&message);
	}
}

// -------------------------------------------------------- //
// BMidiConsumer Implementation
// -------------------------------------------------------- //

void
VSTMidiConsumer::Data(
	uchar *data,
	size_t length,
	bool atomic,
	bigtime_t time) {
	D_HOOK(("VSTMidiConsumer::Data(\n\tcommand: %X\n\ttime: %Ld\n\tnow: %Ld)\n",
			data[0], time, system_time()));

	if (atomic && (length == 3)) {

		// create media_timed_event
		media_timed_event event(time, VSTPlugin::HANDLE_MIDI_EVENT);
		memcpy(&event.user_data[0], &data[0], 3);

		// send the message
		port_id port = AudioMaster::getPortFor(m_effect);
		if (write_port_etc(port, VSTDefs::VST_MIDI_RECEIVED,
						   &event, sizeof(event),
						   B_TIMEOUT, 10000) != B_OK) {
			D_HOOK((" -> failed to notify node !\n"));
		}
	}
}

// END -- VSTMidiConsumer.cpp --
