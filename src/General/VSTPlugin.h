// VSTPlugin.h
//
// * PURPOSE
//	 Wrapper class for the VST Plugin interface
//	 AEffect.
//
// * TODO
//
//
// * HISTORY
//   c.lenz		30dec99		Begun
//

#ifndef __VSTPlugin_H__
#define __VSTPlugin_H__

// Kernel Kit
#include <image.h>
// Media Kit
#include <TimedEventQueue.h>
// Support Kit
#include <String.h>
// VST
#include "aeffectx.h"

class VSTMidiConsumer;
class VSTParameter;
class BParameterGroup;
struct vst_plugin_ref;

class VSTPlugin {

public:						// Constants

	enum event_t {
								// handle incoming MIDI event
								HANDLE_MIDI_EVENT = BTimedEventQueue::B_USER_EVENT,

								// it's time to call the plugins idle function
								CALL_IDLE
	};

	// these are used in combination with the members m_bypass and
	// m_muted. the values mean whether mute/bypass is currently
	// on or off, and intermediate states are need to indicicate
	// the necessity to interpolate (fade in/out).
	enum stage_t {
		INTERNAL = -1, // the plugin is in control
					   // (only applies to bypass)
		OFF = 0,
		ENTERING,
		ON,
		EXITING
	};

	static const size_t			VST_FADE_SAMPLES_LENGTH;

public:							// Ctor/Dtor

	explicit					VSTPlugin(
									vst_plugin_ref *ref);

								~VSTPlugin();

public:							// Settings Management

	BMessage *					loadSettings();

	void						saveSettings(
									BMessage *settings);

public:							// Accessors

	int32						getCategory()
								{
									return m_effect->dispatcher(m_effect, effGetPlugCategory,
																0, 0, 0, 0.0);
								}


	const char *				getName() const
								{ return m_name; }

	bool						canMono()
								{ return (m_effect->flags & effFlagsCanMono); }

	bool						canRealtime();

	bool						canReceiveMidi();

	status_t					initCheck() const
								{ return m_status; }

	bool						isSupported() const;

public:							// Opcode Wrappers

	// dispatches the plugins effOpen opcode, registers
	// the plug with the AudioMaster, and creates the
	// plugs parameter list
	void						open(
									port_id nodePort);

	// frees the plugs parameter list, unregisters with
	// the AudioMaster, and dispatches the effClose opcode
	// to the plug
	void						close();

	// simply dispatches the resume opcode to the plug
	void						resume();

	// simply dispatches the suspend opcode to the plug
	void						suspend();

	// calls the plugs idle funtion; when true is returned,
	// the plugin wants another idle call 'soon'
	bool						callIdle();

	// informs the plug about current frame rate and block size
	void						setFormat(
									float frameRate,
									size_t blockSize);

public:							// Editor Management

	bool						hasEditor()
								{ return (m_effect->flags & effFlagsHasEditor); }

	void						openEditor(
									BMessenger *outMessenger);

	void						updateEditor();

	void						editorClosed()
								{ m_editor = 0; }

public:							// Input/Output Management

	int32						countInputs() const
								{ return m_effect->numInputs; }

	bool						getInputAt(
									int32 index,
									char *outName,
									int32 *outFlags);

	int32						countOutputs() const
								{ return m_effect->numOutputs; }

	bool						getOutputAt(
									int32 index,
									char *outName,
									int32 *outFlags);

public:							// Midi Handling

	void						initMidiEndpoints(
									media_node_id nodeID);

	void						setMidiLatency(
									bigtime_t latency);

public:							// Program & Parameter Handling

	int32						countParameters() const
								{ return m_effect->numParams; }

	int32						countPrograms() const
								{ return m_effect->numPrograms; }

	void						getProgramAt(
									int32 index,
									char outName[]);

	int32						getProgram()
								{
									return m_effect->dispatcher(m_effect, effGetProgram,
																0, 0, 0, 0.0);
								}

	void						setProgram(
									int32 index)
								{
									m_effect->dispatcher(m_effect, effSetProgram, 0,
														 index, 0, 0.0);
								}

	// returns the value of parameter at index; the correct
	// value is stored either in continuousValue (if true
	// returned) or discreteValue (if false returned)
	bool						getParameterAt(
									int32 index,
									float *continuousValue,
									int32 *discreteValue);

	void						setParameterAt(
									int32 index,
									float continuousValue,
									int32 discreteValue);

	void						getParameterInfo(
									int32 index,
									char outName[],
									char outLabel[] = 0,
									char outDisplay[] = 0);

	status_t					populateParameterGroup(
									BParameterGroup *inGroup);

public:							// Buffer Handling

	bool						isMuted() const
								{ return ((m_muted != OFF)
									   && (m_muted != EXITING)); }
	void						setMuted(
									bool muted);

	bool						isBypass() const
								{ return ((m_bypass != ON)
									   && (m_bypass != EXITING)); }
	void						setBypass(
									bool bypass);

	size_t						getTailSize();

	void						process(
									float **inputs,
									float **outputs,
									int32 numFrames,
									bigtime_t startTime);

	bool						processEvents(
									VstEvents *events)
								{
									return m_effect->dispatcher(m_effect, effProcessEvents,
																0, 0, (void *)events, 0.0);
								}

private:						// Class Data

	static image_id				s_image;

private:						// Instance Data

	status_t					m_status;

	image_id					m_image;

	char *						m_name;

	AEffect					   *m_effect;

	BList						m_parameters;

	BWindow					   *m_editor;

	stage_t						m_bypass;

	stage_t						m_muted;

	VSTMidiConsumer *			m_consumer;

	bool						m_running;

	BString						m_settingsName;
};

#endif /*__VSTPlugin_H__*/
