// VSTPlugin.cpp

#include "VSTPlugin.h"
#include "VSTDefs.h"
#include "VSTUtils.h"
#include "AudioMaster.h"
#include "Preferences.h"
#include "VSTEditorWindow.h"
#include "VSTParameter.h"
#include "VSTMidiConsumer.h"

// VST SDK
//#include "AEffEditor.hpp"

// Application Kit
#include <Messenger.h>
// Media Kit
#include <MediaAddOn.h>
#include <MediaDefs.h>
#include <ParameterWeb.h>
// Storage Kit
#include <Path.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_ACCESS(x) //PRINT(x)
#define D_EDITOR(x) //PRINT(x)
#define D_IO(x) //PRINT(x)
#define D_MIDI(x) PRINT(x)
#define D_PARAMETER(x) //PRINT(x)
#define D_OPCODE(x) //PRINT(x)
#define D_BUFFER(x) //PRINT(x)

// -------------------------------------------------------- //
// Class Data
// -------------------------------------------------------- //

const size_t VSTPlugin::VST_FADE_SAMPLES_LENGTH		= 64;

image_id VSTPlugin::s_image							= 0;

// -------------------------------------------------------- //
// + Ctor/Dtor
// -------------------------------------------------------- //

VSTPlugin::VSTPlugin(
	vst_plugin_ref *ref)
	:	m_effect(0),
		m_parameters(0),
		m_editor(0),
		m_bypass(OFF),
		m_muted(OFF),
		m_consumer(NULL),
		m_running(false),
		m_settingsName(ref->path.Leaf()) {
	D_ALLOC(("VSTPlugin::VSTPlugin(info)\n"));

	status_t error;

	error = VSTUtils::loadVSTPlugin(ref, &m_effect);
	if (error) {
		D_ALLOC((" -> could not load plugin '%s'\n",
				 ref->path.Path()));
		m_status = error;
		return;
	}

	m_image = ref->image;

	error = media_realtime_init_image(m_image, B_MEDIA_REALTIME_AUDIO);
	if (error) {
		D_ALLOC((" -> could not realtime-init image (%s)\n",
				 strerror(error)));
	}

	m_name = VSTUtils::makeNameFor(ref->path.Path(), m_effect);
	m_status = B_OK;
}

VSTPlugin::~VSTPlugin() {
	D_ALLOC(("VSTPlugin::~VSTPlugin()\n"));

	if (m_status == B_OK) {
		// close plug and delete editor
		if (m_editor && BMessenger(0, m_editor).IsValid()) {
			m_editor->Lock();
			m_editor->Quit();
		}
		close();
	}
}

// -------------------------------------------------------- //
// Settings Management
// -------------------------------------------------------- //

BMessage *
VSTPlugin::loadSettings() {
	D_ACCESS(("VSTPlugin::loadSettings()\n"));

	Preferences *prefs = Preferences::getInstance();
	if (prefs) {
		return prefs->getPluginSettings(m_settingsName);
	}

	return 0;
}

void
VSTPlugin::saveSettings(
	BMessage *settings) {
	D_ACCESS(("VSTPlugin::loadSettings()\n"));

	Preferences *prefs = Preferences::getInstance();
	if (prefs) {
		prefs->setPluginSettings(m_settingsName, settings);
	}
	delete settings;
}

// -------------------------------------------------------- //
// Accessors
// -------------------------------------------------------- //

bool
VSTPlugin::canRealtime() {
	D_ACCESS(("VSPlugin::canRealtime()\n"));

	char canDo[] = "noRealTime";
	if (m_effect->dispatcher(m_effect, effCanDo, 0, 0,
							 reinterpret_cast<void *>(canDo), 0.0) > 0) {
		return false;
	}

	return true;
}

bool
VSTPlugin::canReceiveMidi() {
	D_ACCESS(("VSPlugin::canReceiveMidi()\n"));

	char canDo[] = "receiveVstMidiEvent";
	if (m_effect->dispatcher(m_effect, effCanDo, 0, 0,
							 reinterpret_cast<void *>(canDo), 0.0) > 0) {
		return true;
	}

	return false;
}

bool
VSTPlugin::isSupported() const {
	D_ACCESS(("VSTPlugin::isSupported()\n"));

	return VSTUtils::isSupported(m_effect);
}

// -------------------------------------------------------- //
// Opcode Wrappers
// -------------------------------------------------------- //

void VSTPlugin::open(
	port_id nodePort) {
	D_OPCODE(("VSTPlugin::open()\n"));

	if (AudioMaster::registerPlugin(m_effect, nodePort) != B_OK) {
		D_OPCODE((" -> could not register with AudioMaster !\n"));
	}

	// populate parameter list
	for (int32 i = 0; i < countParameters(); i++) {
		VSTParameter *param = new VSTParameter(m_effect, i);
		m_parameters.AddItem(reinterpret_cast<void *>(param));
	}

	m_effect->dispatcher(m_effect, effOpen, 0, 0, 0, 0.0);
}

void VSTPlugin::close() {
	D_OPCODE(("VSTPlugin::close()\n"));

	for (int32 i = 0; i < countParameters(); i++) {
		VSTParameter *param = static_cast<VSTParameter *>(m_parameters.ItemAt(0));
		if (m_parameters.RemoveItem(reinterpret_cast<void *>(param))) {
			delete param;
		}
	}

	if (AudioMaster::unregisterPlugin(m_effect) != B_OK) {
		D_OPCODE((" -> could not unregister with AudioMaster !\n"));
	}

	m_effect->dispatcher(m_effect, effClose, 0, 0, 0, 0.0);
}

void VSTPlugin::resume() {
	D_OPCODE(("VSTPlugin::resume()\n"));

	m_effect->dispatcher(m_effect, effMainsChanged, 0, 1, 0, 0.0);
	m_running = true;
}

void VSTPlugin::suspend() {
	D_OPCODE(("VSTPlugin::suspend()\n"));

	m_effect->dispatcher(m_effect, effMainsChanged, 0, 0, 0, 0.0);
	m_running = false;
}

bool VSTPlugin::callIdle() {
	D_OPCODE(("VSTPlugin::callIdle()\n"));

	bool another = true;
	if (m_editor) {
		// need to lock the editor window
		if (m_editor->LockWithTimeout(0) == B_OK) {
			another = m_effect->dispatcher(m_effect, effIdle, 0, 0, 0, 0.0);
			m_editor->Unlock();
		}
	}
	else {
		another = m_effect->dispatcher(m_effect, effIdle, 0, 0, 0, 0.0);
	}

	return another;
}

void
VSTPlugin::setFormat(
	float frameRate,
	size_t blockSize) {
	D_OPCODE(("VSTPlugin::setFormat(%f, %ld)\n", frameRate, blockSize));

	m_effect->dispatcher(m_effect, effSetSampleRate, 0, 0, 0, frameRate);
	AudioMaster::setSampleRateFor(m_effect, frameRate);

	m_effect->dispatcher(m_effect, effSetBlockSize, 0, blockSize, 0, 0.0);
	AudioMaster::setBlockSizeFor(m_effect, blockSize);

	if ( m_editor && !(m_effect->flags & effFlagsHasEditor)
	 && (m_effect->flags & effFlagsHasVu)) {
		D_OPCODE((" -> send format message to editor window (%p)\n",
				  m_editor));
		BMessage message(VSTDefs::VST_SET_VU_RATE);
		message.AddFloat("vu_rate", frameRate / blockSize);
		BMessenger messenger(m_editor);
		status_t error = messenger.SendMessage(&message);
		if (error) {
			D_OPCODE((" -> could not send message ! (%s)\n", strerror(error)));
		}
	}
}

// -------------------------------------------------------- //
// Input & Output Management
// -------------------------------------------------------- //

bool VSTPlugin::getInputAt(
	int32 index,
	char *outName,
	int32 *outFlags) {
	D_IO(("VSTPlugin::getInputAt(%ld)\n", index));

	if (index < countInputs()) {
		VstPinProperties pin;
		bool implemented;
		implemented = m_effect->dispatcher(m_effect, effGetInputProperties, index,
										   0, reinterpret_cast<void *>(&pin), 0.0);
		if (implemented) {
			strcpy(outName, pin.label);
			*outFlags = pin.flags;
			return true;
		}
		else {
			if (countInputs() == 1) {
				sprintf(outName, "%s Input", getName());
			}
			else {
				sprintf(outName, "%s Input %ld", getName(), index + 1);
			}
			*outFlags = kVstPinIsActive;
			return true;
		}
	}

	return false;
}

bool VSTPlugin::getOutputAt(
	int32 index,
	char *outName,
	int32 *outFlags) {
	D_IO(("VSTPlugin::getOutputAt(%ld)\n", index));

	if (index < countOutputs()) {
		VstPinProperties pin;
		if (m_effect->dispatcher(m_effect, effGetOutputProperties, index,
								 0, reinterpret_cast<void *>(&pin), 0.0)) {
			strcpy(outName, pin.label);
			*outFlags = pin.flags;
			return true;
		}
		else {
			if (countOutputs() == 1) {
				sprintf(outName, "%s Output", getName());
			}
			else {
				sprintf(outName, "%s Output %ld", getName(), index + 1);
			}
			*outFlags = kVstPinIsActive;
			return true;
		}
	}

	return false;
}

// -------------------------------------------------------- //
// Program & Parameter Handling
// -------------------------------------------------------- //

void VSTPlugin::getProgramAt(
	int32 index,
	char outName[]) {
	D_PARAMETER(("VSTPlugin::getProgramAt(%ld)\n", index));

	if (outName) {
		int32 currentIndex = m_effect->dispatcher(m_effect, effGetProgram,
												  0, 0, 0, 0.0);
		m_effect->dispatcher(m_effect, effSetProgram, 0, index, 0, 0.0);
		m_effect->dispatcher(m_effect, effGetProgramName, 0, 0,
							 reinterpret_cast<void *>(outName), 0.0);
		m_effect->dispatcher(m_effect, effSetProgram, 0, currentIndex, 0, 0.0);
	}
}

bool VSTPlugin::getParameterAt(
	int32 index,
	float *continuousValue,
	int32 *discreteValue) {
	D_PARAMETER(("VSTPlugin::getParameterAt(%ld)\n", index));

	if (index < countParameters()) {
		D_PARAMETER((" -> plugin parameter\n"));
		VSTParameter *param = static_cast<VSTParameter *>(m_parameters.ItemAt(index));
		if (param && param->isDiscrete()) {
			param->getValue(discreteValue);
		}
		else if (param) {
			param->getValue(continuousValue);
			return true;
		}
	}
	else if (index == countParameters() + VSTParameter::BYPASS) {
		D_PARAMETER((" -> host parameter: BYPASS\n"));
		D_PARAMETER((" -> %s\n", isBypass() ? "is bypassed" : "is not bypassed"));
		*discreteValue = isBypass();
	}
	else if (index == countParameters() + VSTParameter::MUTE) {
		D_PARAMETER((" -> host parameter: MUTE\n"));
		D_PARAMETER((" -> %s\n", isMuted() ? "is muted" : "is not muted"));
		*discreteValue = isMuted();
	}
	return false;
}

void VSTPlugin::getParameterInfo(
	int32 index,
	char outName[],
	char outLabel[],
	char outDisplay[]) {
	D_PARAMETER(("VSTPlugin::getParameterInfo(%ld)\n", index));

	if (outName) {
		m_effect->dispatcher(m_effect, effGetParamName, index, 0,
							 reinterpret_cast<void *>(outName), 0.0);
	}
	if (outLabel) {
		m_effect->dispatcher(m_effect, effGetParamLabel, index, 0,
							 reinterpret_cast<void *>(outLabel), 0.0);
	}
	if (outDisplay) {
		m_effect->dispatcher(m_effect, effGetParamDisplay, index, 0,
							 reinterpret_cast<void *>(outDisplay), 0.0);
	}
}

void VSTPlugin::setParameterAt(
	int32 index,
	float continuousValue,
	int32 discreteValue) {
	D_PARAMETER(("VSTPlugin::setParameterAt(%ld)\n", index));

	if (index < countParameters()) {
		float value = 0.0f;
		VSTParameter *param = static_cast<VSTParameter *>(m_parameters.ItemAt(index));
		if (param && param->isDiscrete()) {
			value = param->setValue(discreteValue);
		}
		else if (param) {
			value = param->setValue(continuousValue);
		}
	}
	else if (index == countParameters() + VSTParameter::BYPASS) {
		setBypass(discreteValue);
	}
	else if (index == countParameters() + VSTParameter::MUTE) {
		setMuted(discreteValue);
	}

	if (m_editor) {
		updateEditor();
	}
}

status_t VSTPlugin::populateParameterGroup(
	BParameterGroup *group) {
	D_PARAMETER(("VSTPlugin::populateParameterGroup()\n"));

	BParameterGroup *effectGroup = group->MakeGroup("Master");

	// Add the 'Bypass' option
	if (countInputs() > 0) {
		BDiscreteParameter *bypassParam;
		bypassParam = effectGroup->MakeDiscreteParameter(countParameters() + VSTParameter::BYPASS,
														 B_MEDIA_NO_TYPE,
														 "Bypass", B_MUTE);
	}

	// Add the 'Mute' option
	if (countOutputs() > 0) {
		BDiscreteParameter *muteParam;
		muteParam = effectGroup->MakeDiscreteParameter(countParameters() + VSTParameter::MUTE,
													   B_MEDIA_NO_TYPE,
													   "Mute", B_MUTE);
	}

	if (countParameters() == 0) {
		// nothing more to do
		return B_OK;
	}

	BParameterGroup *paramGroup = group->MakeGroup(getName());
	// Add every parameter defined in the plugin
	for (int32 i = 0; i < countParameters(); i++) {
		VSTParameter *param = static_cast<VSTParameter *>(m_parameters.ItemAt(i));
		if (param) {
			param->createParameter(paramGroup);
		}
	}

	return B_OK;
}

// -------------------------------------------------------- //
// Midi Handling
// -------------------------------------------------------- //

void
VSTPlugin::initMidiEndpoints(
	media_node_id nodeID) {
	D_MIDI(("VSTPlugin::initMidiEndpoints()\n"));

	if (!m_consumer) {
		m_consumer = new VSTMidiConsumer(getName(), m_effect,
										 getCategory(), nodeID);
	}
}

void
VSTPlugin::setMidiLatency(
	bigtime_t latency) {
	D_MIDI(("VSTPlugin::setMidiLatency(%Ld)\n", latency));

	if (m_consumer) {
		D_MIDI((" -> set consumer latency\n"));
		m_consumer->SetLatency(latency);
	}

	D_MIDI((" -> consumer latency is: %Ld\n", m_consumer->Latency()));
}

// -------------------------------------------------------- //
// Editor Management
// -------------------------------------------------------- //

void VSTPlugin::openEditor(
	BMessenger *outMessenger) {
	D_EDITOR(("VSTPlugin::openEditor()\n"));

	if (!m_editor) {
		m_editor = new VSTEditorWindow(getName(), m_effect, this);
		outMessenger = new BMessenger(0, m_editor);
		outMessenger->SendMessage(VSTDefs::VST_START_EDITOR);

		D_EDITOR((" -> m_editor = %p\n", m_editor));
	}
}

void VSTPlugin::updateEditor() {
	D_EDITOR(("VSTPlugin::updateEditor()\n"));

	if (m_editor) {
		BMessenger messenger(0, m_editor);
		messenger.SendMessage(VSTDefs::VST_UPDATE_DISPLAY);
	}
}

// -------------------------------------------------------- //
// Buffer Handling
// -------------------------------------------------------- //

void VSTPlugin::setMuted(
	bool muted) {
	D_BUFFER(("VSTPlugin::setMuted()\n"));

	if (muted) {
		m_muted = m_running ? ENTERING : ON;
	}
	else {
		m_muted = m_running ? EXITING : OFF;
	}
}

void VSTPlugin::setBypass(
	bool bypass) {
	D_BUFFER(("VSTPlugin::setBypass()\n"));

	if (!m_effect->dispatcher(m_effect, effSetBypass, 0,
							  bypass, 0, 0.0)) {
		// the plug doesn't handle this itself, we'll do it
		if (bypass) {
			m_bypass = m_running ? ENTERING : ON;
		}
		else {
			m_bypass = m_running ? EXITING : OFF;
		}
	}
	else {
		if (bypass) {
			m_bypass = INTERNAL;
		}
		else {
			m_bypass = OFF;
		}
	}
}

size_t VSTPlugin::getTailSize() {
	D_BUFFER(("VSTPlugin::getTailSize()\n"));

	return m_effect->dispatcher(m_effect, effGetTailSize, 0,
								0, 0, 0.0);
}

// TODO: why is there no short-cut when the plugin is currently
// muted. we should be able to return an initialized buffer as
// output then.
void VSTPlugin::process(
	float **inputs,
	float **outputs,
	int32 numFrames,
	bigtime_t startTime) {
	D_BUFFER(("VSTPlugin::process()\n"));

	if ((m_bypass == ON) && (m_muted == OFF)) {
		// simply copy input buffers to output buffers
		if (countInputs() == countOutputs()) {
			for (int32 i = 0; i < countInputs(); i++) {
				memcpy(reinterpret_cast<void *>(outputs[i]),
					   reinterpret_cast<void *>(inputs[i]),
					   numFrames * sizeof(float));
			}
		}
		else {
			for (int32 i = 0; i < countOutputs(); i++) {
				memcpy(reinterpret_cast<void *>(outputs[i]),
					   reinterpret_cast<void *>(inputs[0]),
					   numFrames * sizeof(float));
			}
		}
		return;
	}

	// let the plugin do it's work
	if (m_effect->flags & effFlagsCanReplacing) {
		// the plugin will replace the contents of the output buffer, so we don't
		// need to initialize
		m_effect->processReplacing(m_effect, inputs, outputs, numFrames);
	}
	else {
		// the plugin will add it's results to the values of the output buffer, so
		// initialize output buffers first
		for (int32 i = 0; i < countOutputs(); i++) {
			for (int32 j = 0; j < numFrames; j++) {
				outputs[i][j] = 0.0;
			}
		}
		m_effect->process(m_effect, inputs, outputs, numFrames);
	}

	// if the plugin provides peak information AND we are using the default editor
	// AND the editor window is currently active, retrieve the peak info and send it
	// to the window.
	//
	// it DOES suck to have this in here
	if (startTime && m_editor
	 && !(m_effect->flags & effFlagsHasEditor)
	 &&  (m_effect->flags & effFlagsHasVu)) {
		int32 peak = m_effect->dispatcher(m_effect, effGetVu, 0, 0, 0, 0);
		BMessage message(VSTDefs::VST_UPDATE_VU);
		message.AddInt32("peak", peak);
		status_t error = BMessenger(m_editor).SendMessage(&message);
		if (error) {
			D_BUFFER((" -> could not send message ! (%s)\n", strerror(error)));
		}
	}

	// check if any actions are required by the state of the m_muted member
	if (m_muted == ENTERING) {
		// mute has been enabled, so we fade the output signal into
		// silence
		for (int32 i = 0; i < countOutputs(); i++) {
			float *buffer = &outputs[i][numFrames - VST_FADE_SAMPLES_LENGTH];
			float fade = 1.0f;
			do {
				*(buffer++) *= fade;
				fade -= 1.0f / VST_FADE_SAMPLES_LENGTH;
			} while (fade > 0.0f);
		}
		// mute is now on
		m_muted = ON;
		return;
	}
	else if (m_muted == EXITING) {
		// mute has been disabled, so we fade the output signal back to
		// full gain
		for (int32 i = 0; i < countOutputs(); i++) {
			float *buffer = outputs[i];
			float fade = 0.0f;
			do {
				*(buffer++) *= fade;
				fade += 1.0f / VST_FADE_SAMPLES_LENGTH;
			} while (fade < 1.0f);
		}
		// mute is now off
		m_muted = OFF;
		return;
	}

	// check if any actions are required by the state of the m_bypass member
	if (m_bypass == ENTERING) {
		// bypass has been enabled, so we fade the output signal into the
		// original input signal
		if (countInputs() == countOutputs()) {
			for (int32 i = 0; i < countOutputs(); i++) {
				float *inBuffer = &inputs[i][numFrames - VST_FADE_SAMPLES_LENGTH];
				float *outBuffer = &outputs[i][numFrames - VST_FADE_SAMPLES_LENGTH];
				float fade = 1.0f;
				do {
					*outBuffer *= fade;
					*(outBuffer++) += (1.0f - fade) * *(inBuffer++);
					fade -= 1.0f / VST_FADE_SAMPLES_LENGTH;
				} while (fade > 0.0f);
			}
		}
		else {
			for (int32 i = 0; i < countOutputs(); i++) {
				float *inBuffer = &inputs[0][numFrames - VST_FADE_SAMPLES_LENGTH];
				float *outBuffer = &outputs[i][numFrames - VST_FADE_SAMPLES_LENGTH];
				float fade = 1.0f;
				do {
					*outBuffer *= fade;
					*(outBuffer++) += (1.0f - fade) * *(inBuffer++);
					fade -= 1.0f / VST_FADE_SAMPLES_LENGTH;
				} while (fade > 0.0f);
			}
		}
		m_bypass = ON;
		return;
	}
	else if (m_bypass == EXITING) {
		// bypass has been disabled, so we fade the output signal into the
		// signal produced by the plugin
		if (countInputs() == countOutputs()) {
			for (int32 i = 0; i < countOutputs(); i++) {
				float *inBuffer = inputs[i];
				float *outBuffer = outputs[i];
				float fade = 0.0f;
				do {
					*outBuffer *= fade;
					*(outBuffer++) += (1.0f - fade) * *(inBuffer++);
					fade += 1.0f / VST_FADE_SAMPLES_LENGTH;
				} while (fade < 1.0f);
			}
		}
		else {
			for (int32 i = 0; i < countOutputs(); i++) {
				float *inBuffer = inputs[0];
				float *outBuffer = outputs[i];
				float fade = 0.0f;
				do {
					*outBuffer *= fade;
					*(outBuffer++) += (1.0f - fade) * *(inBuffer++);
					fade += 1.0f / VST_FADE_SAMPLES_LENGTH;
				} while (fade < 1.0f);
			}
		}
		m_bypass = OFF;
		return;
	}
}

// END -- VSTPlugin.cpp --
