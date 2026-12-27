// AudioMaster.cpp

#include "AudioMaster.h"
#include "VSTDefs.h"

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_CALLBACK(x) //PRINT (x)
#define D_INTERNAL(x) //PRINT (x)
#define D_MANAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// plug_map_entry struct
// -------------------------------------------------------- //

struct plug_map_entry {

					plug_map_entry(
						AEffect *vstEffect,
						port_id nodePort)
					: effect(vstEffect),
					  port(nodePort),
					  sample_rate(0.0),
					  block_size(0)
					  { }

	AEffect		   *effect;
	port_id			port;

	float			sample_rate;
	size_t			block_size;
};

// -------------------------------------------------------- //
// Static Init
// -------------------------------------------------------- //

AudioMaster *AudioMaster::s_audioMaster = 0;

// -------------------------------------------------------- //
// # Hidden Ctor/Dtor
// -------------------------------------------------------- //

AudioMaster::AudioMaster()
	: m_plugMap(0) {
	D_ALLOC(("AudioMaster::AudioMaster()\n"));

	m_plugMap = new BList();
}

AudioMaster::~AudioMaster() {
	D_ALLOC(("AudioMaster::~AudioMaster()\n"));
}

// -------------------------------------------------------- //
// + Plugin Management
// -------------------------------------------------------- //

status_t AudioMaster::registerPlugin(
	AEffect *effect,
	port_id nodePort) {
	D_MANAGE(("AudioMaster::registerPlugin()\n"));

	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		master->m_plugMap->AddItem(reinterpret_cast<void *>
								   (new plug_map_entry(effect, nodePort)));
		master->m_lock.Unlock();
		return B_OK;
	}

	return B_ERROR;
}

status_t AudioMaster::unregisterPlugin(
	AEffect *effect) {
	D_MANAGE(("AudioMaster::unregisterPlugin()\n"));

	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			master->m_plugMap->RemoveItem(entry);
			delete entry;
		}
		master->m_lock.Unlock();
		return B_OK;
	}

	return B_ERROR;
}

port_id AudioMaster::getPortFor(
	AEffect *effect) {
	D_MANAGE(("AudioMaster::getPortFor()\n"));

	port_id port = 0;
	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			port = entry->port;
		}
		master->m_lock.Unlock();
	}

	return port;
}

float
AudioMaster::getSampleRateFor(
	AEffect *effect) {
	D_MANAGE(("AudioMaster::getSampleRateFor()\n"));

	float value = 0.0;
	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			value = entry->sample_rate;
		}
		master->m_lock.Unlock();
	}

	return value;
}

void
AudioMaster::setSampleRateFor(
	AEffect *effect,
	float rate) {
	D_MANAGE(("AudioMaster::setSampleRateFor()\n"));

	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			entry->sample_rate = rate;
		}
		master->m_lock.Unlock();
	}
}

size_t
AudioMaster::getBlockSizeFor(
	AEffect *effect) {
	D_MANAGE(("AudioMaster::getBlockSizeFor()\n"));

	size_t value = 0;
	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			value = entry->block_size;
		}
		master->m_lock.Unlock();
	}

	return value;
}

void
AudioMaster::setBlockSizeFor(
	AEffect *effect,
	size_t size) {
	D_MANAGE(("AudioMaster::setBlockSizeFor()\n"));

	AudioMaster *master = getInstance();
	if (master && master->m_lock.Lock()) {
		plug_map_entry *entry = master->findEntry(effect);
		if (entry) {
			entry->block_size = size;
		}
		master->m_lock.Unlock();
	}
}

// -------------------------------------------------------- //
// + AudioMaster Callback Function
// -------------------------------------------------------- //

long AudioMaster::callback(
	AEffect *effect,
	long opcode,
	long index,
	long value,
	void *ptr,
	float opt) {
	D_CALLBACK(("AudioMaster::callback()\n"));

	switch (opcode) {
		case audioMasterAutomate: {
			D_CALLBACK((" -> opcode: audioMasterAutomate\n"));

			return automate(effect, index, opt);
		}
		case audioMasterVersion: {
			D_CALLBACK((" -> opcode: audioMasterVersion\n"));

			return 2;
		}
		case audioMasterCurrentId: {
			D_CALLBACK((" -> opcode: audioMasterCurrentId\n"));

			return 0;
		}
		case audioMasterIdle: {
			D_CALLBACK((" -> opcode: audioMasterIdle\n"));

			// ignore => editor window calls effEditIdle by itself
			return true;
		}
		case audioMasterPinConnected: {
			D_CALLBACK((" -> opcode: audioMasterPinConnected\n"));

			return 0;
		}
		case audioMasterWantMidi: {
			D_CALLBACK((" -> opcode: audioMasterWantMidi\n"));

			port_id port = getPortFor(effect);
			if (write_port_etc(port, VSTDefs::VST_WANTS_MIDI, 0, 0,
							   B_TIMEOUT, 10000) != B_OK) {
				D_CALLBACK((" -> failed to notify node !\n"));
			}
			return 0;
		}
		case audioMasterGetTime: {
			D_CALLBACK((" -> opcode: audioMasterGetTime\n"));

			return 0;
		}
		case audioMasterProcessEvents: {
			D_CALLBACK((" -> opcode: audioMasterProcessEvents\n"));

			return 0;
		}
		case audioMasterSetTime: {
			D_CALLBACK((" -> opcode: audioMasterSetTime\n"));

			return 0;
		}
		case audioMasterTempoAt: {
			D_CALLBACK((" -> opcode: audioMasterTempoAt\n"));

			return 0;
		}
		case audioMasterGetNumAutomatableParameters: {
			D_CALLBACK((" -> opcode: audioMasterGetNumAutomatableParameters\n"));

			return effect->numParams;
		}
		case audioMasterGetParameterQuantization: {
			D_CALLBACK((" -> opcode: audioMasterGetParameterQuantization\n"));
			return 1;
		}
		case audioMasterIOChanged: {
			D_CALLBACK((" -> opcode: audioMasterIOChanged\n"));

			// send the message
			port_id port = getPortFor(effect);
			if (write_port_etc(port, VSTDefs::VST_IO_CHANGED, 0, 0,
							   B_TIMEOUT, 10000) != B_OK) {
				D_CALLBACK((" -> failed to notify node !\n"));
			}
			return 0;
		}
		case audioMasterNeedIdle: {
			D_CALLBACK((" -> opcode: audioMasterNeedIdle\n"));

			// send the message
			port_id port = getPortFor(effect);
			if (write_port_etc(port, VSTDefs::VST_NEEDS_IDLE, 0, 0,
							   B_TIMEOUT, 10000) != B_OK) {
				D_CALLBACK((" -> failed to notify node !\n"));
			}
			return 0;
		}
		case audioMasterSizeWindow: {
			D_CALLBACK((" -> opcode: audioMasterSizeWindow\n"));
			return 0;
		}
		case audioMasterGetSampleRate: {
			D_CALLBACK((" -> opcode: audioMasterGetSampleRate\n"));

			float rate = getSampleRateFor(effect);
			effect->dispatcher(effect, effSetSampleRate, 0, 0, 0, rate);
			return true;
		}
		case audioMasterGetBlockSize: {
			D_CALLBACK((" -> opcode: audioMasterGetBlockSize\n"));

			size_t size = getBlockSizeFor(effect);
			effect->dispatcher(effect, effSetBlockSize, 0, size, 0, 0.0);
			return true;
		}
		case audioMasterGetInputLatency: {
			D_CALLBACK((" -> opcode: audioMasterGetInputLatency\n"));
			return 0;
		}
		case audioMasterGetOutputLatency: {
			D_CALLBACK((" -> opcode: audioMasterGetOutputLatency\n"));
			return 0;
		}
		case audioMasterGetPreviousPlug: {
			D_CALLBACK((" -> opcode: audioMasterGetPreviousPlug\n"));
			return 0;
		}
		case audioMasterGetNextPlug: {
			D_CALLBACK((" -> opcode: audioMasterGetNextPlug\n"));
			return 0;
		}
		case audioMasterWillReplaceOrAccumulate: {
			D_CALLBACK((" -> opcode: audioMasterWillReplaceOrAccumulate\n"));
			return 1;
		}
		case audioMasterGetCurrentProcessLevel: {
			D_CALLBACK((" -> opcode: audioMasterGetCurrentProcessLevel\n"));
			return 0;
		}
		case audioMasterGetAutomationState: {
			D_CALLBACK((" -> opcode: audioMasterGetAutomationState\n"));
			return 4;
		}
		case audioMasterSetOutputSampleRate: {
			D_CALLBACK((" -> opcode: audioMasterSetOutputSampleRate\n"));
			break;
		}
		case audioMasterGetSpeakerArrangement: {
			D_CALLBACK((" -> opcode: audioMasterGetSpeakerArrangement\n"));
			break;
		}
		case audioMasterGetVendorString: {
			D_CALLBACK((" -> opcode: audioMasterGetVendorString\n"));
			strcpy(static_cast<char *>(ptr), "Christopher Lenz");
			return true;
		}
		case audioMasterGetProductString: {
			D_CALLBACK((" -> opcode: audioMasterGetProductString\n"));
			strcpy(static_cast<char *>(ptr), "VSTAddOn");
			return true;
		}
		case audioMasterGetVendorVersion: {
			D_CALLBACK((" -> opcode: audioMasterGetVendorVersion\n"));
			return 40; // Version 0.4
		}
		case audioMasterVendorSpecific: {
			D_CALLBACK((" -> opcode: audioMasterGetVendorSpecific\n"));
			return 0;
		}
		case audioMasterSetIcon: {
			D_CALLBACK((" -> opcode: audioMasterSetIcon\n"));
			return 0;
		}
		case audioMasterCanDo: {
			D_CALLBACK((" -> opcode: audioMasterCanDo\n"));
			const char *text = reinterpret_cast<const char *>(ptr);
			if (!text) {
				return 0;
			}
			if (strcmp(text, "sendVstEvents") == 0) 			return -1;
			if (strcmp(text, "sendVstMidiEvent") == 0) 			return -1;
			if (strcmp(text, "sendVstTimeInfo") == 0)			return -1;
			if (strcmp(text, "receiveVstEvents") == 0)			return -1;
			if (strcmp(text, "reveiceVstMidiEvent") == 0)		return -1;
			if (strcmp(text, "receiveVstTimeInfo") == 0)		return -1;
			if (strcmp(text, "reportConnectionChanges") == 0)	return 1;
			if (strcmp(text, "acceptIOChanges") == 0)			return 1;
			if (strcmp(text, "sizeWindow") == 0)				return 1;
			if (strcmp(text, "asyncProcessing") == 0)			return -1;
			if (strcmp(text, "offline") == 0)					return -1;
			if (strcmp(text, "supplyIdle") == 0)				return 1;
			if (strcmp(text, "supportShell") == 0)				return -1;
			return 0;
		}
		case audioMasterGetLanguage: {
			D_CALLBACK((" -> opcode: audioMasterGetLanguage\n"));
			return kVstLangEnglish;
		}
		case audioMasterOpenWindow: {
			D_CALLBACK((" -> opcode: audioMasterOpenWindow\n"));
			return 0;
		}
		case audioMasterCloseWindow: {
			D_CALLBACK((" -> opcode: audioMasterCloseWindow\n"));
			return 0;
		}
		case audioMasterGetDirectory: {
			D_CALLBACK((" -> opcode: audioMasterGetDirectory\n"));
			return 0;
		}
		case audioMasterUpdateDisplay: {
			D_CALLBACK((" -> opcode: audioMasterUpdateDisplay\n"));

			// send the message
			port_id port = getPortFor(effect);
			if (write_port_etc(port, VSTDefs::VST_UPDATE_DISPLAY, 0, 0,
							   B_TIMEOUT, 10000) != B_OK) {
				D_CALLBACK((" -> failed to notify node !\n"));
			}
			return true;
		}
	}
	return 0;
}

int32 AudioMaster::automate(
	AEffect *effect,
	int32 index,
	float value) {
	D_CALLBACK(("AudioMaster::automate(%ld, %f)\n",
				index, value));

	// create message
	VSTParameterChangedMessage message;
	message.id = index;
	message.value = value;

	// send the message
	port_id port = getPortFor(effect);
	if (write_port_etc(port, VSTDefs::VST_PARAMETER_CHANGED,
					   &message, sizeof(message),
					   B_TIMEOUT, 10000) != B_OK) {
		D_CALLBACK((" -> failed to notify node !\n"));
	}
	return 0;
}

// -------------------------------------------------------- //
// # Internal Methods
// -------------------------------------------------------- //

AudioMaster *AudioMaster::getInstance() {
	D_INTERNAL(("AudioMaster::getInstance()\n"));

	if (!s_audioMaster) {
		s_audioMaster = new AudioMaster();
	}
	return s_audioMaster;
}

plug_map_entry *AudioMaster::findEntry(
	AEffect *effect) const {
	D_INTERNAL(("AudioMaster::findEntry()\n"));

	for (int i = 0; i < m_plugMap->CountItems(); i++) {
		plug_map_entry *entry = static_cast<plug_map_entry *>(m_plugMap->ItemAt(i));
		if (entry->effect == effect) {
			return entry;
		}
	}
	return 0;
}

// END -- AudioMaster.cpp --
