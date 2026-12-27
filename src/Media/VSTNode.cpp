// VSTNode.cpp
// Portions copyright 1999, Be Incorporated. All rights reserved.
// See NOTICES.md for the Be Sample Code License.

#include "VSTNode.h"

#include "SoundUtils.h"
#include "VSTDefs.h"
#include "VSTPlugin.h"
#include "VSTParameter.h"

// Application Kit
#include <Messenger.h>
// Kernel Kit
#include <scheduler.h>
// Media Kit
#include <ParameterWeb.h>
#include <TimeSource.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)		// Constructor/Destructor
#define D_BASIC(x) //PRINT(x)		// Basic Implementation
#define D_MESSAGE(x) //PRINT(x)		// - HandleMessage()
#define D_EVENT(x) //PRINT(x)		// - HandleEvent()
#define D_PARAMETER(x) //PRINT(x)	// Parameter Handling
#define D_MIDI(x) //PRINT(x)		// Midi Handling
#define D_FORMAT(x) //PRINT(x)		// Format Management
#define D_LATENCY(x) //PRINT(x)		// Latency Management
#define D_IO //PRINT(x)				// Input/Output Management

// -------------------------------------------------------- //
// Constants
// -------------------------------------------------------- //

const uint32
VSTNode::VST_PREFERRED_BUFFER_SIZE = 512;

const float
VSTNode::VST_PREFERRED_FRAME_RATE = 44100.0;

const bigtime_t
VST_IDLE_CALL_INTERVAL = 100 * 1000; /* 100 ms */

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

VSTNode::VSTNode(
	const char *name,
	VSTPlugin *plugIn,
	BMediaAddOn *addOn,
	int32 internalID)
	: BMediaNode(name),
	  BControllable(),
	  BMediaEventLooper(),
	  m_plugIn(plugIn),
	  m_inputBuffers(0),
	  m_outputBuffers(0),
	  m_nextStartTime(0LL),
	  m_events(0),
	  m_addOn(addOn),
	  m_internalID(internalID),
	  m_firstInput(0),
	  m_firstOutput(0),
	  m_frameRate(media_raw_audio_format::wildcard.frame_rate),
	  m_framesPerBuffer(0),
	  m_processingLatencyDirty(true),
	  m_downstreamLatencyDirty(true),
	  m_maxEvents(0) {
	D_ALLOC(("VSTNode::VSTNode()\n"));

	m_outputBuffers = new (float *)[m_plugIn->countOutputs()];
	if (m_plugIn->countOutputs() > 0) {
		m_inputBuffers = new (float *)[m_plugIn->countInputs()];
	}
	else {
		m_inputBuffers = 0;
	}
}

VSTNode::~VSTNode() {
	D_ALLOC(("VSTNode::~VSTNode()\n"));

	if (m_plugIn->canReceiveMidi()) {
		freeEventList();
	}

	// delete inputs
	VSTInput *input = m_firstInput;
	while (input) {
		VSTInput *temp = input->getNextInput();
		delete input;
		input = temp;
	}

	// delete outputs
	VSTOutput *output = m_firstOutput;
	while (output) {
		VSTOutput *temp = output->getNextOutput();
		delete output;
		output = temp;
	}

	// delete the plugin
	delete m_plugIn;
	m_plugIn = 0;

	// shut down
	Quit();
}

// -------------------------------------------------------- //
// Basic Implementation
// -------------------------------------------------------- //

// + BMediaNode
BMediaAddOn *
VSTNode::AddOn(
	int32* outInternalID) const {
	D_BASIC(("VSTNode::AddOn()\n"));

	if (outInternalID) {
		*outInternalID = m_internalID;
	}
	return m_addOn;
}

// # BMediaNode
void
VSTNode::NodeRegistered() {
	D_BASIC(("VSTNode::NodeRegistered()\n"));

	// init the plugin
	m_plugIn->open(ControlPort());

	// register midi endpoint, if needed
	if (m_plugIn->canReceiveMidi()) {
		m_plugIn->initMidiEndpoints(ID());
	}

	// init parameter web
	_initParameters();

	// pass thru to MediaEventLooper implementation
	BMediaEventLooper::NodeRegistered();
}

// + BMediaNode
status_t
VSTNode::HandleMessage(
	int32 message,
	const void *data,
	size_t size) {
	D_MESSAGE(("VSTNode::HandleMessage()\n"));

	switch (message) {
		case VSTDefs::VST_PARAMETER_CHANGED: {
			D_MESSAGE((" -> VSTDefs::VST_PARAMETER_CHANGED\n"));

			const VSTParameterChangedMessage *message;
			message = reinterpret_cast<const VSTParameterChangedMessage *>(data);
			D_MESSAGE((" -> for parameter %ld with value %f\n",
					   message->id, message->value));
			const void *value = 0;
			size_t size = 0;
			if (message->id >= m_plugIn->countParameters()) {
				D_MESSAGE((" -> bypass/mute param\n"));
				int32 ival = static_cast<int32>(message->value);
				value = reinterpret_cast<const void *>(&ival);
				size = sizeof(int32);
			}
			else {
				value = reinterpret_cast<const void *>(&message->value);
				size = sizeof(float);
			}
			BroadcastNewParameterValue(TimeSource()->Now(), message->id,
									   const_cast<void *>(value), size);
			return B_OK;
		}
		case VSTDefs::VST_NEEDS_IDLE: {
			D_MESSAGE((" -> VSTDefs::VST_NEEDS_IDLE\n"));

			// just push an idle event on the queue
			media_timed_event ev(TimeSource()->Now() + VST_IDLE_CALL_INTERVAL,
								 VSTPlugin::CALL_IDLE);
			EventQueue()->AddEvent(ev);
			return B_OK;
		}
		case VSTDefs::VST_WANTS_MIDI: {
			D_MESSAGE((" -> VSTDefs::VST_WANTS_MIDI\n"));

			// delegate to VSTPlugin
			m_plugIn->initMidiEndpoints(ID());
		}
		case VSTDefs::VST_UPDATE_DISPLAY: {
			D_MESSAGE((" -> VSTDefs::VST_UPDATE_DISPLAY\n"));

			// delegate to VSTPlugin
			m_plugIn->updateEditor();
			return B_OK;
		}
		case VSTDefs::VST_EDITOR_CLOSED: {
			D_MESSAGE((" -> VSTDefs::VST_EDITOR_CLOSED\n"));

			// if object still exists, notify
			if (m_plugIn) {
				m_plugIn->editorClosed();
			}
			return B_OK;
		}
		default: {
			status_t error = B_OK;
			if (((error = BControllable::HandleMessage(message, data, size)) != B_OK)
			 && ((error = BMediaNode::HandleMessage(message, data, size)) != B_OK)) {
				BMediaNode::HandleBadMessage(message, data, size);
			}
			return error;
		}
	}
}

// # BMediaEventLooper
void
VSTNode::HandleEvent(
	const media_timed_event *event,
	bigtime_t howLate,
	bool realTimeEvent) {
	D_EVENT(("VSTNode::HandleEvent()\n"));

	switch (event->type) {
		case VSTPlugin::HANDLE_MIDI_EVENT: {
			D_EVENT((" -> VSTPlugin::VST_HANDLE_MIDI\n"));

			addMidiEvent(reinterpret_cast<const uchar *>(event->user_data),
						 event->event_time,
						 TimeSource()->RealTimeFor(m_nextStartTime,
												   getDownstreamLatency()));
			break;
		}
		case BTimedEventQueue::B_PARAMETER:	{
			D_EVENT((" -> BTimedEventQueue::B_PARAMETER\n"));

			// acquire both discrete and continuos interpretations of the parameter
			// value and let the plugin decide which to use
			int32 paramID = event->bigdata;
			int32 discreteValue = *reinterpret_cast<const int32 *>(event->user_data);
			float continuousValue = *reinterpret_cast<const float *>(event->user_data);
			m_plugIn->setParameterAt(paramID, continuousValue, discreteValue);
			break;
		}
		case BTimedEventQueue::B_START: {
			D_EVENT((" -> BTimedEventQueue::B_START\n"));

			// resume the plugin
			m_plugIn->resume();
			// push an initial idle call on the queue
			media_timed_event ev(event->event_time + VST_IDLE_CALL_INTERVAL,
								 VSTPlugin::CALL_IDLE);
			EventQueue()->AddEvent(ev);
			// call hook function (optionally to be implemented by sub-classes)
			started(event->event_time);
			break;
		}
		case BTimedEventQueue::B_STOP: {
			D_EVENT((" -> BTimedEventQueue::B_STOP\n"));

			// suspend the plugin
			m_plugIn->suspend();
			// When we handle a stop, we must ensure that downstream consumers don't
			// get any more buffers from us.  This means we have to flush any pending
			// buffer-producing events from the queue.
			EventQueue()->FlushEvents(0, BTimedEventQueue::B_ALWAYS, true,
									  BTimedEventQueue::B_HANDLE_BUFFER);
			// call hook function (optionally to be implement by sub-classes)
			stopped(event->event_time);
			break;
		}
		case VSTPlugin::CALL_IDLE: {
			D_EVENT((" -> VSTPlugin::CALL_IDLE\n"));

			// call the plugins idle method
			if (m_plugIn->callIdle()) {
				// the plugin still needs idle calls, push another event
				media_timed_event ev(TimeSource()->Now() + VST_IDLE_CALL_INTERVAL,
									 VSTPlugin::CALL_IDLE);
				EventQueue()->AddEvent(ev);
			}
			break;
		}
		default: {
			D_EVENT((" -> (unknown event_type)\n"));
		}
	}
}

// -------------------------------------------------------- //
// Parameter Handling
// -------------------------------------------------------- //

// # BControllable
status_t
VSTNode::GetParameterValue(
	int32 id,
	bigtime_t *outLastChangeTime,
	void *outValue,
	size_t *ioSize) {
	D_PARAMETER(("VSTNode::GetParameterValue(%ld)\n", id));

	if (id >= m_plugIn->countParameters() + VSTParameter::MAX_HOST_PARAMETER) {
		return B_BAD_INDEX;
	}

	int32 discreteValue = 0;
	float continuousValue = 0.0f;
	if (m_plugIn->getParameterAt(id, &continuousValue, &discreteValue)) {
		// -> continuous
		D_PARAMETER((" -> continuous, value = %f\n", continuousValue));
		*reinterpret_cast<float *>(outValue) = continuousValue;
		*ioSize = sizeof(float);
		return B_OK;
	}
	else {
		// -> discrete
		D_PARAMETER((" -> discrete, value = %ld\n", discreteValue));
		*reinterpret_cast<int32 *>(outValue) = discreteValue;
		*ioSize = sizeof(int32);
		return B_OK;
	}
}

// # BControllable
void
VSTNode::SetParameterValue(
	int32 id,
	bigtime_t changeTime,
	const void *value,
	size_t size) {
	D_PARAMETER(("VSTNode::SetParameterValue()\n"));

	// queue a parameter-change event
	media_timed_event ev(changeTime, BTimedEventQueue::B_PARAMETER, 0,
						 BTimedEventQueue::B_NO_CLEANUP, size, id,
						 const_cast<char *>(static_cast<const char *>(value)),
						 size);
	EventQueue()->AddEvent(ev);
}

// # BControllable
status_t
VSTNode::StartControlPanel(
	BMessenger *outMessenger) {
	D_PARAMETER(("VSTNode::StartControlPanel()\n"));

	m_plugIn->openEditor(outMessenger);
	return B_OK;
}

// - (internal)
void
VSTNode::_initParameters() {
	D_PARAMETER(("VSTNode::_initParameters()\n"));

	BParameterWeb *web = new BParameterWeb();
	BParameterGroup *group = web->MakeGroup(Name());
	if (m_plugIn->populateParameterGroup(group) == B_OK) {
		if (web->CountGroups() > 0) {
			SetParameterWeb(web);
		}
	}
}

// -------------------------------------------------------- //
// Midi Handling
// -------------------------------------------------------- //

void
VSTNode::addMidiEvent(
	const uchar bytes[3],
	bigtime_t eventTime,
	bigtime_t bufferStartTime) {
	D_MIDI(("VSTNode::addMidiEvent(0x%X, %Ld)\n",
			bytes[0], eventTime - bufferStartTime));

	if ((RunState() == B_STARTED)
	 && (m_events->numEvents < m_maxEvents)) {
		int32 i = m_events->numEvents++;
		D_MIDI((" -> adding event no. %ld\n", i));
		VstMidiEvent *ev = reinterpret_cast<VstMidiEvent *>(m_events->events[i]);
		ev->type = kVstMidiType;
		ev->byteSize = 24;
		bigtime_t offset = eventTime - bufferStartTime;
		ev->deltaFrames = frames_for_duration(m_frameRate, offset >= 0 ? offset : 0);
		memcpy(ev->midiData, bytes, 3);
		D_MIDI((" -> next event will be no. %ld\n", m_events->numEvents));
	}
}

void
VSTNode::allocEventList(
	int32 maxCount) {
	D_MIDI(("VSTNode::allocEventList(%ld)\n", maxCount));

	if (m_events != NULL) {
		D_MIDI((" -> already allocated!\n"));
		return;
	}

	m_events = (VstEvents *)malloc(sizeof(VstEvents) + (maxCount - 2) * sizeof(VstEvent *));
	m_events->numEvents = 0;
	for (int32 i = 0; i < maxCount; i++) {
		m_events->events[i] = new VstEvent;
	}
	m_maxEvents = maxCount;
}

void
VSTNode::freeEventList() {
	D_MIDI(("VSTNode::freeEventList()\n"));

	if (m_events == NULL) {
		D_MIDI((" -> already free'd\n"));
		return;
	}

	m_events->numEvents = 0;
	free(m_events);
	m_events = 0;
	m_maxEvents = 0;
}

void
VSTNode::initEventList(
	int32 eventType) {
	D_MIDI(("VSTNode::initEventList(%ld)\n", eventType));

	switch (eventType) {
		case kVstMidiType: {
			for (int32 i = 0; i < m_maxEvents; i++) {
				VstMidiEvent *ev = reinterpret_cast<VstMidiEvent *>(m_events->events[i]);
				ev->type = kVstMidiType;
				ev->byteSize = 24;
				memset((void *)&ev->deltaFrames, 0, 24);
			}
			break;
		}
		default: {
			// no other event types defined currently
			break;
		}
	}
}

// -------------------------------------------------------- //
// Input/Output Management
// -------------------------------------------------------- //

void
VSTNode::addInput(
	VSTInput *input,
	bool alternate) {

	if (!m_firstInput) {
		m_firstInput = input;
	}
	else {
		VSTInput *i = inputAt(0);
		while (i->getNextInput()) {
			i = i->getNextInput();
		}
		i->setNextInput(input);
		if (alternate) {
			i->setAlternateInput(input);
		}
	}
}

void
VSTNode::connectInput(
	VSTInput *input,
	const media_source &source,
	const media_format &format) {

	// if this is the first connection, do some extra work
	if ((!m_firstInput || !m_firstInput->isAnyConnected())
	 && (!m_firstOutput || !m_firstOutput->isAnyConnected())) {
		setCommonFormat(format.u.raw_audio);
	}

	input->connectTo(source, format);
	if (input->getAlternateInput() == m_firstInput) {
		m_firstInput = input;
	}

	m_processingLatencyDirty = true;
}

void
VSTNode::disconnectInput(
	VSTInput *input) {

	input->disconnect();
	if (input == m_firstInput) {
		VSTInput *alternate = input->getAlternateInput();
		if (alternate && alternate->getChannelCount() > 1) {
			m_firstInput = alternate;
		}
	}

	// if this was the last connection, reset the format and latency
	if (!m_firstInput->isAnyConnected() && !m_firstOutput->isAnyConnected()) {
		resetCommonFormat();
	}

	m_processingLatencyDirty = true;
}

VSTInput *
VSTNode::getFirstConnectedInput() const {

	if (!m_firstInput || m_firstInput->isConnected())
		return m_firstInput;

	return m_firstInput->getNextConnected();
}

void
VSTNode::addOutput(
	VSTOutput *output) {

	if (!m_firstOutput) {
		m_firstOutput = output;
	}
	else {
		VSTOutput *o = outputAt(0);
		while (o->getNextOutput()) {
			o = o->getNextOutput();
		}
		o->setNextOutput(output);
	}
}

void
VSTNode::connectOutput(
	VSTOutput *output,
	const media_destination &destination,
	const media_format &format) {

	// if this is the first connection, set format and calculate processing latency
	if ((!m_firstInput || !m_firstInput->isAnyConnected())
	 && (!m_firstOutput || !m_firstOutput->isAnyConnected())) {
		setCommonFormat(format.u.raw_audio);
	}

	// connect and init the output
	output->connectTo(destination, format);

	m_processingLatencyDirty = true;
}

void
VSTNode::disconnectOutput(
	VSTOutput *output) {

	output->disconnect();

	// if this was the last connection, reset the format and latency
	if ((m_firstInput && !m_firstInput->isAnyConnected())
	 && (m_firstOutput && !m_firstOutput->isAnyConnected())) {
		resetCommonFormat();
	}

	m_processingLatencyDirty = true;
}

VSTOutput *
VSTNode::getFirstConnectedOutput() const {

	if (!m_firstOutput || m_firstOutput->isConnected())
		return m_firstOutput;

	return m_firstOutput->getNextConnected();
}

// -------------------------------------------------------- //
// Format Management
// -------------------------------------------------------- //

bool
VSTNode::isCommonFormatSet() const {
	D_FORMAT(("VSTNode::isCommonFormatSet()\n"));

	if ((m_frameRate != media_raw_audio_format::wildcard.frame_rate)
	 && (m_framesPerBuffer != 0))
		return true;

	return false;
}

void
VSTNode::resetCommonFormat() {
	D_FORMAT(("VSTNode::resetCommonFormat()\n"));

	m_frameRate = media_raw_audio_format::wildcard.frame_rate;
	m_framesPerBuffer = 0;

	VSTInput *input = inputAt(0);
	while (input) {
		input->init(0);
		input = input->getNextInput();
	}
	VSTOutput *output = outputAt(0);
	while (output) {
		output->init(0);
		output = output->getNextOutput();
	}

	// free array of vst midi events, if exists
	if (m_plugIn->canReceiveMidi()) {
		freeEventList();
	}

	// adapt our threads priority
	SetPriority(B_NORMAL_PRIORITY);
}

void
VSTNode::setCommonFormat(
	const  media_multi_audio_format &format) {
	D_FORMAT(("VSTNode::setCommonFormat()\n"));

	// save the common format fields
	m_frameRate = format.frame_rate;
	m_framesPerBuffer = frames_per_buffer(format);
	D_FORMAT((" -> connected with sample-rate %.2f and %ld frames per buffer\n",
			  m_frameRate, m_framesPerBuffer));
	D_FORMAT((" -> with %ld channels\n", format.channel_count));
	SetBufferDuration(buffer_duration(format));

	// make the inputs & outputs allocate buffers of appropriate size
	VSTInput *input = inputAt(0);
	while (input) {
		input->init(m_framesPerBuffer);
		input = input->getNextInput();
	}
	VSTOutput *output = outputAt(0);
	while (output) {
		output->init(m_framesPerBuffer);
		output = output->getNextOutput();
	}

	// reserve an appropriate array for vst midi events
	if (m_plugIn->canReceiveMidi()) {
		freeEventList();
		allocEventList(m_framesPerBuffer);
		initEventList(kVstMidiType);
	}

	// inform the plugin
	m_plugIn->setFormat(m_frameRate, m_framesPerBuffer);

	// adapt our threads priority
	int32 priority = suggest_thread_priority(B_LIVE_AUDIO_MANIPULATION,
											 buffers_for_duration(format, 1000 * 1000),
											 0,
											 m_processingLatency);
	SetPriority(priority);
	D_FORMAT((" -> thread priority set to %ld\n", priority));
}

// -------------------------------------------------------- //
// Latency Management
// -------------------------------------------------------- //

bigtime_t
VSTNode::getConversionLatency() const {
	D_LATENCY(("VSTNode::getDownstreamLatency()\n"));

	bigtime_t latency = 0LL;
	VSTOutput *output = outputAt(0);
	while (output) {
		latency += output->getConversionLatency();
		output = output->getNextOutput();
	}

	return latency;
}

bigtime_t
VSTNode::getDownstreamLatency() {
	D_LATENCY(("VSTNode::getDownstreamLatency()\n"));

	if (m_downstreamLatencyDirty) {
		m_downstreamLatency = 0LL;
		VSTOutput *o = getFirstConnectedOutput();
		while (o) {
			if (o->getDownstreamLatency() > m_downstreamLatency) {
				m_downstreamLatency = o->getDownstreamLatency();
			}
			o = o->getNextConnected();
		}
		m_downstreamLatencyDirty = false;
	}

	return m_downstreamLatency;
}

bool
VSTNode::setDownstreamLatencyFor(
	VSTOutput *output,
	bigtime_t latency) {
	D_LATENCY(("VSTNode::setDownstreamLatencyFor(%s, %Ld)\n",
			   output->getName(), latency));

	if (output->getDownstreamLatency() != latency) {
		output->setDownstreamLatency(latency);
		m_downstreamLatencyDirty = true;
		return true;
	}

	return false;
}

bigtime_t
VSTNode::getProcessingLatency() {
	D_LATENCY(("VSTNode::getProcessingLatency()\n"));

	if (m_processingLatencyDirty) {
		float latency = static_cast<float>(estimateProcessingLatency()) / 1000.0f;
		m_processingLatency = static_cast<bigtime_t>(latency * 1100);
		m_processingLatencyDirty = false;
	}

	return m_processingLatency;
}

// END -- VSTNode.cpp --
