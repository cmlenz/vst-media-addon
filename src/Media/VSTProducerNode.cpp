// VSTProducerNode.cpp
// Portions copyright 1999, Be Incorporated. All rights reserved.
// See NOTICES.md for the Be Sample Code License.

#include "VSTProducerNode.h"
#include "VSTDefs.h"
#include "VSTPlugin.h"
#include "VSTInput.h"
#include "VSTOutput.h"
#include "VSTParameter.h"
#include "SoundUtils.h"

// Application Kit
#include <Messenger.h>
// Kernel Kit
#include <scheduler.h>
// Media Kit
#include <Buffer.h>
#include <BufferGroup.h>
#include <ParameterWeb.h>
#include <TimeSource.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)		// Constructor/Destructor
#define D_BASIC(x) //PRINT(x)		// Basic Implementation
#define D_MESSAGE(x) //PRINT(x)		// - HandleMessage()
#define D_EVENT(x) //PRINT(x)		// - HandleEvent()
#define D_IO(x) //PRINT(x)			// Input/Output Management
#define D_FORMAT(x) //PRINT(x)		// Format Negotiations
#define D_CONNECT(x) //PRINT(x)		// Connecting
#define D_TIMING(x) //PRINT(x)		// Timing & Latency
#define D_BUFFER(x) //PRINT(x)		// Buffer Handling
#define D_PARAMETER(x) //PRINT(x)	// Parameter Handling

// -------------------------------------------------------- //
// *** Constructor/Destructor
// -------------------------------------------------------- //

VSTProducerNode::VSTProducerNode(
	const char *name,
	VSTPlugin *plugIn,
	BMediaAddOn *addOn,
	int32 internalID)
	: BMediaNode(name),
	  VSTNode(name, plugIn, addOn, internalID),
	  BBufferProducer(B_MEDIA_RAW_AUDIO) {
	D_ALLOC(("VSTProducerNode::VSTProducerNode()\n"));

}

VSTProducerNode::~VSTProducerNode() {
	D_ALLOC(("VSTProducerNode::~VSTProducerNode()\n"));

}

// -------------------------------------------------------- //
// Basic Implementation
// -------------------------------------------------------- //

// # VSTNode
void
VSTProducerNode::NodeRegistered() {
	D_BASIC(("VSTProducerNode::NodeRegistered()\n"));

	// init I/O
	_initOutputs();

	// pass thru to VSTNode implementation
	VSTNode::NodeRegistered();
}

// + BMediaNode
status_t
VSTProducerNode::HandleMessage(
	int32 message,
	const void *data,
	size_t size) {
	D_MESSAGE(("VSTProducerNode::HandleMessage()\n"));

	switch (message) {
		case VSTDefs::VST_IO_CHANGED: {
			D_MESSAGE((" -> VSTDefs::VST_IO_CHANGED\n"));

			// "uh, oh ! what we gonna do now ??"
			// "think of something, QUICK !"
			// "we're doomed! aaarrrggghhh......"
			return B_OK;
		}
		case VSTDefs::VST_MIDI_RECEIVED: {
			D_MESSAGE((" -> VSTDefs::VST_MIDI_RECEIVED\n"));

			const media_timed_event *event;
			event = reinterpret_cast<const media_timed_event *>(data);

			if (event->event_time < m_nextStartTime + BufferDuration()) {
				HandleEvent(event, 0, true);
				return B_OK;
			}
			RealTimeQueue()->AddEvent(*event);
			return B_OK;
		}
		default: {
			status_t error = B_OK;
			if (((error = BBufferProducer::HandleMessage(message, data, size)) != B_OK)
			 && ((error = VSTNode::HandleMessage(message, data, size)) != B_OK)) {
				BMediaNode::HandleBadMessage(message, data, size);
			}
			return error;
		}
	}
}

// # BMediaEventLooper
void
VSTProducerNode::HandleEvent(
	const media_timed_event *event,
	bigtime_t howLate,
	bool realTimeEvent) {
	D_EVENT(("VSTProducerNode::HandleEvent()\n"));

	switch (event->type) {
		case BTimedEventQueue::B_HANDLE_BUFFER:	{
			D_EVENT((" -> BTimedEventQueue::B_HANDLE_BUFFER\n"));

			_produceBuffer(event->event_time);

			// schedule the next buffer
			m_nextStartTime = event->event_time + BufferDuration();
			media_timed_event nextEvent(m_nextStartTime,
										BTimedEventQueue::B_HANDLE_BUFFER);
			EventQueue()->AddEvent(nextEvent);
			break;
		}
		default: {
			VSTNode::HandleEvent(event, howLate, realTimeEvent);
		}
	}
}

void
VSTProducerNode::started(
	bigtime_t time)
{
	// don't do anything if we're already running
	if (RunState() != B_STARTED)
	{
		// We want to start sending buffers now, so we set up the buffer-sending
		// and fire off the first "produce a buffer" event.
		m_nextStartTime = time;
		media_timed_event event(m_nextStartTime, BTimedEventQueue::B_HANDLE_BUFFER);

		// Alternatively, we could call HandleEvent() directly with this event, to avoid a trip through
		// the event queue, like this:
		//
		//		this->HandleEvent(&firstBufferEvent, 0, false);
		//
		EventQueue()->AddEvent(event);
	}
}

void
VSTProducerNode::stopped(
	bigtime_t time)
{
	// When we handle a stop, we must ensure that downstream consumers don't
	// get any more buffers from us.  This means we have to flush any pending
	// buffer-producing events from the queue.
	EventQueue()->FlushEvents(0, BTimedEventQueue::B_ALWAYS, true, BTimedEventQueue::B_HANDLE_BUFFER);
}

// -------------------------------------------------------- //
// Input/Output Management
// -------------------------------------------------------- //

// # BBufferProducer
status_t
VSTProducerNode::GetNextOutput(
	int32 *cookie,
	media_output *outOutput) {
	D_IO(("VSTProducerNode::GetNextOutput(%ld)\n", *cookie));

	VSTOutput *output = outputAt(*cookie);
	if (!output) {
		D_IO((" -> no output at index %ld\n", *cookie));
		return B_BAD_INDEX;
	}

	*outOutput = output->getOutput();
	if (!output->isConnected()) {
		outOutput->format.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
		outOutput->format.u.raw_audio.channel_count = output->getChannelCount();
		outOutput->format.u.raw_audio.frame_rate = getFrameRate();
		outOutput->format.u.raw_audio.buffer_size = getFramesPerBuffer() ?
													getFramesPerBuffer() * sizeof(float)
												    * outOutput->format.u.raw_audio.channel_count :
													media_raw_audio_format::wildcard.buffer_size;
		outOutput->format.u.raw_audio.byte_order = B_HOST_IS_BENDIAN ?
												   B_MEDIA_BIG_ENDIAN :
												   B_MEDIA_LITTLE_ENDIAN;
		outOutput->format.u.raw_audio.channel_mask = (output->getChannelCount() == 1) ?
													 B_CHANNEL_CENTER :
													 B_CHANNEL_LEFT | B_CHANNEL_RIGHT;
	}

	// increment cookie to point to next output
	output = output->getNextOutput();
	if (output) {
		*cookie = output->getID();
	}
	else {
		*cookie += 1;
	}

	return B_OK;
}

// # BBufferProducer
void
VSTProducerNode::EnableOutput(
	const media_source &source,
	bool enabled,
	int32 *_deprecated_) {
	D_IO(("VSTProducerNode::EnableOutput()\n"));

	VSTOutput *output = outputAt(source.id);
	if (!output) {
		D_IO((" -> no output at index %ld\n", source.id));
		return;
	}

	output->setEnabled(enabled);
}

// - (internal)
void
VSTProducerNode::_initOutputs() {
	D_IO(("VSTProducerNode::_initOutputs()\n"));

	int32 outputNum = 0;

	for (int32 i = 0; i < m_plugIn->countOutputs(); i += 2) {

		// mono output
		if ((m_plugIn->countOutputs() % 2)
		 && (i == (m_plugIn->countOutputs() - 1))) {
			char name[B_MEDIA_NAME_LENGTH];
			if (outputNum) {
				sprintf(name, "%s Mono Output %ld", Name(), outputNum + 1);
			}
			else {
				sprintf(name, "%s Mono Output", Name());
			}
			addOutput(new VSTOutput(name, i, Node(), kVstPinIsActive));
			break;
		}

		// stereo output
		char name[B_MEDIA_NAME_LENGTH];
		if (outputNum) {
			sprintf(name, "%s Stereo Output %ld", Name(), outputNum + 1);
		}
		else {
			sprintf(name, "%s Stereo Output", Name());
		}
		addOutput(new VSTOutput(name, i, Node(), kVstPinIsActive | kVstPinIsStereo));
		outputNum++;
	}
}

// -------------------------------------------------------- //
// Format Negotiations
// -------------------------------------------------------- //

// # BBufferProducer
status_t
VSTProducerNode::FormatSuggestionRequested(
	media_type type,
	int32 quality,
	media_format *format) {
	D_FORMAT(("VSTProducerNode::FormatSuggestionRequested()\n"));

	if (type != B_MEDIA_RAW_AUDIO) {
		D_FORMAT((" -> the requested media type isn't audio !\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	format->type = B_MEDIA_RAW_AUDIO;
	format->u.raw_audio = media_raw_audio_format::wildcard;
	format->u.raw_audio.frame_rate = 44100.0f;
	format->u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
	if (m_plugIn->countOutputs() > 1) {
		format->u.raw_audio.channel_count = 2;
	}
	else {
		format->u.raw_audio.channel_count = 1;
	}

	return B_OK;
}

// # BBufferProducer
status_t
VSTProducerNode::FormatProposal(
	const media_source &source,
	media_format *format) {
	D_FORMAT(("VSTProducerNode::FormatProposal()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_FORMAT((" -> the source isn't referring to one of our outputs !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	// check media type
	if (format->type != B_MEDIA_RAW_AUDIO) {
		D_FORMAT((" -> the requested media type isn't audio !\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	// prefer floating point output format
	if (format->u.raw_audio.format == media_raw_audio_format::wildcard.format) {
		D_FORMAT((" -> specializing format to B_AUDIO_FLOAT\n"));
		format->u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
	}

	// prefer mono output
	if (format->u.raw_audio.channel_count == media_raw_audio_format::wildcard.channel_count) {
		D_FORMAT((" -> specializing channel_count to 1\n"));
		format->u.raw_audio.channel_count = output->getChannelCount();
	}
	// require mono if outputs cannot be joined
	else if (format->u.raw_audio.channel_count != output->getChannelCount()) {
		D_FORMAT((" -> cannot support channel_count of %ld !\n",
				  format->u.raw_audio.channel_count));
		return B_MEDIA_BAD_FORMAT;
	}

	// require the same frame rate on all inputs & outputs
	if (format->u.raw_audio.frame_rate == media_raw_audio_format::wildcard.frame_rate) {
		if (isCommonFormatSet()) {
			format->u.raw_audio.frame_rate = getFrameRate();
		}
		else {
			format->u.raw_audio.frame_rate = VSTNode::VST_PREFERRED_FRAME_RATE;
		}
	}
	else {
		if ((format->u.raw_audio.frame_rate != getFrameRate())
		 && (isCommonFormatSet())) {
			D_FORMAT((" !! different frame rate than currently used requested !\n"));
			D_FORMAT(("    [ current: %f      requested: %f]\n", m_frameRate, format->u.raw_audio.frame_rate));
			return B_MEDIA_BAD_FORMAT;
		}
	}

	// require the same number of frames per buffer on all inputs & outputs
	if (format->u.raw_audio.buffer_size == media_raw_audio_format::wildcard.buffer_size) {
		if (isCommonFormatSet()) {
			format->u.raw_audio.buffer_size = getFramesPerBuffer()
											  * bytes_per_frame(format->u.raw_audio);
		}
		else {
			format->u.raw_audio.buffer_size = VSTNode::VST_PREFERRED_BUFFER_SIZE
											  * bytes_per_frame(format->u.raw_audio);
		}
	}
	else {
		if ((frames_per_buffer(format->u.raw_audio) != getFramesPerBuffer())
		 && (isCommonFormatSet())) {
			D_FORMAT((" !! different buffer size than currently used requested !\n"));
			D_FORMAT(("    [current: %ld       requested: %ld ]\n", m_framesPerBuffer, frames_per_buffer(format->u.raw_audio)));
			return B_MEDIA_BAD_FORMAT;
		}
	}

	return B_OK;
}

// # BBufferProducer
status_t
VSTProducerNode::FormatChangeRequested(
	const media_source &source,
	const media_destination &destination,
	media_format *format,
	int32 *_deprecated_)
{
	D_FORMAT(("VSTProducerNode::FormatChangeRequested()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_FORMAT((" -> the source isn't referring to one of our outputs !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	// check destination
	if (!output->isConnectedTo(destination)) {
		D_FORMAT((" -> output isn't connected to that destination !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	// check media type
	if (format->type != B_MEDIA_RAW_AUDIO) {
		D_FORMAT((" -> the requested media type isn't audio !\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	// require the same frame rate on all inputs & outputs
	if (format->u.raw_audio.frame_rate != getFrameRate()) {
		D_FORMAT((" !! different frame rate than currently used requested !\n"));
		// +++ request format changes on all connected inputs and outputs
		return B_MEDIA_BAD_FORMAT;
	}

	// require the same number of frames per buffer on all inputs & outputs
	if (frames_per_buffer(format->u.raw_audio) != getFramesPerBuffer()) {
		D_FORMAT((" !! different buffer size than currently used requested !\n"));
		// +++ request format changes on all connected inputs and outputs
		return B_MEDIA_BAD_FORMAT;
	}

	output->setFormat(format->u.raw_audio.format);
	output->setChannelCount(format->u.raw_audio.channel_count);
	output->setByteOrder(format->u.raw_audio.byte_order);

	return B_OK;
}

// -------------------------------------------------------- //
// Connecting
// -------------------------------------------------------- //

// # BBufferProducer
status_t
VSTProducerNode::PrepareToConnect(
	const media_source &source,
	const media_destination &destination,
	media_format *format,
	media_source *outSource,
	char *outName)
{
	D_CONNECT(("VSTProducerNode::PrepareToConnect()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_CONNECT((" -> the source isn't referring to one of our outputs !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	// check sources' connection state
	if (output->isConnected() || output->isReserved()) {
		D_CONNECT((" -> the output is already connected/reserved !\n"));
		return B_MEDIA_ALREADY_CONNECTED;
	}

	// check destination
	if (destination.port == ControlPort()) {
		D_CONNECT((" -> trying to connect to ourselves !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	// check media type
	if (format->type != B_MEDIA_RAW_AUDIO) {
		D_CONNECT((" -> the requested media type isn't audio !\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	// specialize byte order if necessary
	if (format->u.raw_audio.byte_order == media_raw_audio_format::wildcard.byte_order) {
		D_CONNECT((" -> specializing byte_order to host endianess\n"));
		format->u.raw_audio.byte_order = B_HOST_IS_BENDIAN ?
										 B_MEDIA_BIG_ENDIAN : B_MEDIA_LITTLE_ENDIAN;
	}

	// reserve the output
	output->reserveFor(destination);

	// pass back source & output name
	*outSource = output->getOutput().source;
	strcpy(outName, output->getName());

	return B_OK;
}

// # BBufferProducer
void
VSTProducerNode::Connect(
	status_t status,
	const media_source &source,
	const media_destination &destination,
	const media_format &format,
	char *ioName) {
	D_CONNECT(("VSTProducerNode::Connect()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_CONNECT((" -> the source isn't referring to one of our outputs !\n"));
		return;
	}

	if (!output->isReservedFor(destination)) {
		D_CONNECT((" -> output was not reserved for that destination !\n"));
		return;
	}

	// check status
	if (status < B_OK) {
		D_CONNECT((" -> connection failed at consumer !\n"));
		output->unreserve();
		return;
	}

	connectOutput(output, destination, format);

	// update processing & downstream latency
	media_node_id timeSource;
	bigtime_t latency = 0LL;
	FindLatencyFor(destination, &latency, &timeSource);
	setDownstreamLatencyFor(output, latency);

	// update processing & downstream latency
	_updateLatency();

	// and name this side of the connection
	strcpy(ioName, output->getName());
}

// # BBufferProducer
void
VSTProducerNode::Disconnect(
	const media_source &source,
	const media_destination &destination) {
	D_CONNECT(("VSTProducerNode::Disconnect()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_CONNECT((" -> the source isn't referring to our output !\n"));
		return;
	}

	// check destination
	if (!output->isConnectedTo(destination)) {
		D_CONNECT((" -> we were not connected to that destination !\n"));
		return;
	}

	// disconnect and reset the outputs format
	disconnectOutput(output);

	// update processing & downstream latency
	_updateLatency();
}

// -------------------------------------------------------- //
// Timing & Latency
// -------------------------------------------------------- //

// # BBufferProducer
status_t
VSTProducerNode::GetLatency(
	bigtime_t *outLatency) {
	D_TIMING(("VSTProducerNode::GetLatency()\n"));

	*outLatency = EventLatency() + SchedulingLatency();
	D_TIMING((" -> returning %ld\n", *outLatency));

	return B_OK;
}

// # BBufferProducer
void
VSTProducerNode::LatencyChanged(
	const media_source &source,
	const media_destination &destination,
	bigtime_t newLatency,
	uint32 flags) {
	D_TIMING(("VSTProducerNode::LatencyChanged()\n"));

	VSTOutput *output = outputAt(source.id);

	// check source
	if (!output) {
		D_TIMING((" -> the source isn't referring to our output !\n"));
		return;
	}

	// check destination
	if (!output->isConnectedTo(destination)) {
		D_TIMING((" -> we were not connected to that destination !\n"));
		return;
	}

	if (setDownstreamLatencyFor(output, newLatency))
		_updateLatency();
}

// # BBufferProducer
void
VSTProducerNode::LateNoticeReceived(
	const media_source &source,
	bigtime_t howLate,
	bigtime_t atPerformanceTime) {
	D_TIMING(("VSTProducerNode::LateNoticeReceived()\n"));

	// check source
	if (!outputAt(source.id)) {
		D_TIMING((" -> the source isn't referring to our output !\n"));
		return;
	}

	// check that we're connected to any producers
	if (!isAnyOutputConnected()) {
		D_TIMING((" -> No output to blame.\n"));
		return;
	}

	// +++ reschedule
}

// - (internal)
void
VSTProducerNode::_updateLatency() {
	D_TIMING(("VSTProducerNode::_updateLatency()\n"));

	// update event latency & inform producers about the change
	SetEventLatency(getDownstreamLatency() + getProcessingLatency());
	D_TIMING((" -> LATENCIES:\n\tprocessing: %12Ld\n\tdownstream: %12Ld\n\tscheduling: %12Ld\n\tevent:      %12Ld\n",
			  getProcessingLatency(), getDownstreamLatency(),
			  SchedulingLatency(), EventLatency()));

	m_plugIn->setMidiLatency(EventLatency());
}

// # VSTNode
bigtime_t
VSTProducerNode::estimateProcessingLatency() {
	D_TIMING(("VSTProducerNode::estimateProcessingLatency()\n"));

	bigtime_t processingLatency = 0LL;

	// accumulate conversion latency for inputs
	float *inputs[m_plugIn->countInputs()];
	VSTInput *input = inputAt(0);
	for (int32 i = 0; i < m_plugIn->countInputs(); i++) {
		inputs[i] = new float[getFramesPerBuffer()];
	}
	while (input) {
		processingLatency += input->getConversionLatency();
		input = input->getNextInput();
	}
	D_TIMING((" -> input conversion latency is %ld\n", processingLatency));

	// accumulate conversion latency for outputs
	float *outputs[m_plugIn->countOutputs()];
	for (int32 i = 0; i < m_plugIn->countOutputs(); i++) {
		outputs[i] = new float[getFramesPerBuffer()];
	}
	processingLatency += getConversionLatency();
	D_TIMING((" -> conversion latency is %ld\n", processingLatency));

	// run the test
	D_TIMING((" -> run the test\n"));
	m_plugIn->resume();
	bigtime_t start = system_time();
	m_plugIn->process(inputs, outputs, getFramesPerBuffer(), 0LL);
	processingLatency += system_time() - start;
	m_plugIn->suspend();
	D_TIMING((" -> processing finished, latency = %ld\n", processingLatency));

	// clean up
	for (int32 i = m_plugIn->countInputs() - 1; i >= 0; i--) {
		delete [] inputs[i];
	}
	for (int32 i = m_plugIn->countOutputs() - 1; i >= 0; i--) {
		delete [] outputs[i];
	}

	return processingLatency;
}

// -------------------------------------------------------- //
// Buffer Handling
// -------------------------------------------------------- //

// # BBufferProducer
void
VSTProducerNode::AdditionalBufferRequested(
	const media_source &source,
	media_buffer_id	previousBufferID,
	bigtime_t previousTime,
	const media_seek_tag *previousTag) {
	D_BUFFER(("VSTProducerNode::AdditionalBufferRequested()\n"));

	if (!outputAt(source.id)) {
		D_BUFFER((" -> the source isn't referring to one of our outputs !\n"));
		return;
	}

	/*** real functionality goes here ***/
}

// # BBufferProducer
status_t
VSTProducerNode::SetBufferGroup(
	const media_source &source,
	BBufferGroup *group) {
	D_BUFFER(("VSTProducerNode::SetBufferGroup()\n"));

	VSTOutput *output = outputAt(source.id);

	if (!output) {
		D_BUFFER((" -> the source isn't referring to one of our outputs !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	output->setBufferGroup(group);

	return B_ERROR;
}

void
VSTProducerNode::_produceBuffer(
	bigtime_t startTime) {
	//D_BUFFER(("VSTNode::_produceBuffer(%Ld)\n", startTime));

	// +++ implemented for one connection only
	VSTOutput *output = outputAt(0);
	while (output) {
		output->requestBuffer(m_outputBuffers, startTime);
		output = output->getNextOutput();
	}

	// if the plugin wants midi input, find midi events that fall into the
	// time span of the buffer, and forward them to the plugins processEvents()
	// function.
	// +++
	if (m_events->numEvents > 0) {
		D_BUFFER((" -> %ld MIDI events to process (%p)...\n", m_events->numEvents, m_events));
		for (int32 i = 0; i < m_events->numEvents; i++) {
			D_BUFFER(("\t -> one %ld type event at %ld (%p)\n",
					  (m_events->events[i])->type,
					  (m_events->events[i])->deltaFrames,
					  m_events->events[i]));
		}
		m_plugIn->processEvents((VstEvents *)m_events);
	}

	m_plugIn->process(m_outputBuffers, m_outputBuffers, getFramesPerBuffer(),
					  startTime);

	output = getFirstConnectedOutput();
	while (output) {
		if (output->isEnabled()) {
			BBuffer *buffer = output->getBuffer();
			if (SendBuffer(buffer, output->getOutput().destination) != B_OK) {
				D_BUFFER((" -> buffer not sent to output %ld !\n",
						  output->getID()));
				buffer->Recycle();
			}
		}
		output = output->getNextConnected();
	}

	m_events->numEvents = 0;
}

// END -- VSTProducerNode.cpp --
