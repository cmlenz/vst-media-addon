// VSTFilterNode.cpp

#include "VSTFilterNode.h"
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
// *** Internal Constants
// -------------------------------------------------------- //

const bigtime_t VST_IDLE_CALL_INTERVAL = 100 * 1000; /* 100 ms */

const bigtime_t	VST_DEFAULT_TAIL_DURATION = 1000 * 1000; /* 1 sec */

// -------------------------------------------------------- //
// *** Constructor/Destructor
// -------------------------------------------------------- //

VSTFilterNode::VSTFilterNode(
	const char *name,
	VSTPlugin *plugIn,
	BMediaAddOn *addOn,
	int32 internalID)
	: BMediaNode(name),
	  VSTNode(name, plugIn, addOn, internalID),
	  BBufferConsumer(B_MEDIA_RAW_AUDIO),
	  BBufferProducer(B_MEDIA_RAW_AUDIO) {
	D_ALLOC(("VSTFilterNode::VSTFilterNode()\n"));

}

VSTFilterNode::~VSTFilterNode() {
	D_ALLOC(("VSTFilterNode::~VSTFilterNode()\n"));

}

// -------------------------------------------------------- //
// Basic Implementation
// -------------------------------------------------------- //

// # VSTNode
void
VSTFilterNode::NodeRegistered() {
	D_BASIC(("VSTFilterNode::NodeRegistered()\n"));

	// init I/O
	_initInputs();
	_initOutputs();

	// pass thru to VSTNode implementation
	VSTNode::NodeRegistered();
}

// + BMediaNode
status_t
VSTFilterNode::HandleMessage(
	int32 message,
	const void *data,
	size_t size) {
	D_MESSAGE(("VSTFilterNode::HandleMessage()\n"));

	switch (message) {
		case VSTDefs::VST_IO_CHANGED: {
			D_MESSAGE((" -> VSTDefs::VST_IO_CHANGED\n"));

			// "uh, oh ! what we gonna do now ??"
			// "think of something, QUICK !"
			// "we're doomed! aaarrrggghhh......"
			return B_OK;
		}
		default: {
			status_t error = B_OK;
			if (((error = BBufferConsumer::HandleMessage(message, data, size)) != B_OK)
			 && ((error = BBufferProducer::HandleMessage(message, data, size)) != B_OK)
			 && ((error = VSTNode::HandleMessage(message, data, size)) != B_OK)) {
				BMediaNode::HandleBadMessage(message, data, size);
			}
			return error;
		}
	}
}

// # BMediaEventLooper
void
VSTFilterNode::HandleEvent(
	const media_timed_event *event,
	bigtime_t howLate,
	bool realTimeEvent) {
	D_EVENT(("VSTFilterNode::HandleEvent()\n"));

	switch (event->type) {
		case BTimedEventQueue::B_HANDLE_BUFFER:	{
			D_EVENT((" -> BTimedEventQueue::B_HANDLE_BUFFER\n"));

			BBuffer *buffer = static_cast<BBuffer *>(event->pointer);
			_handleBuffer(buffer);
			break;
		}
		case BTimedEventQueue::B_DATA_STATUS: {
			D_EVENT((" -> BTimedEventQueue::B_DATA_STATUS\n"));

			VSTInput *input = inputAt(event->bigdata);
			if (input) {
				D_EVENT((" -> for input %ld status %ld\n", input->getID(), event->data));
				input->setDataStatus(event->data);
			}
			break;
		}
		default: {
			D_EVENT((" -> (unknown event_type)\n"));
		}
	}
}

// -------------------------------------------------------- //
// Input/Output Management
// -------------------------------------------------------- //

// # BBufferConsumer
status_t
VSTFilterNode::GetNextInput(
	int32 *cookie,
	media_input *outInput) {
	D_IO(("VSTFilterNode::GetNextInput(%ld)\n", *cookie));

	// find the input, cookie should be the inputs destination.id
	VSTInput *input = inputAt(*cookie);
	if (!input) {
		D_IO((" -> no input at index %ld\n", *cookie));
		return B_BAD_INDEX;
	}

	// copy the input into outInput
	*outInput = input->getInput();
	if (!input->isConnected()) {
		outInput->format.u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
		outInput->format.u.raw_audio.channel_count = input->getChannelCount();
		outInput->format.u.raw_audio.frame_rate = getFrameRate();
		outInput->format.u.raw_audio.buffer_size = getFramesPerBuffer() ?
												   getFramesPerBuffer() * sizeof(float)
												   * outInput->format.u.raw_audio.channel_count :
												   media_raw_audio_format::wildcard.buffer_size;
		outInput->format.u.raw_audio.byte_order = B_HOST_IS_BENDIAN ?
												  B_MEDIA_BIG_ENDIAN :
												  B_MEDIA_LITTLE_ENDIAN;
		outInput->format.u.raw_audio.channel_mask = (input->getChannelCount() == 1) ?
													B_CHANNEL_CENTER :
													B_CHANNEL_LEFT | B_CHANNEL_RIGHT;
	}

	// increment cookie to point to next input
	input = input->getNextInput();
	if (input) {
		*cookie = input->getID();
	}
	else {
		*cookie += 1;
	}

	return B_OK;
}

// # BBufferConsumer
void
VSTFilterNode::ProducerDataStatus(
	const media_destination &destination,
	int32 status,
	bigtime_t atPerformanceTime) {
	D_IO(("VSTFilterNode::ProducerDataStatus()\n"));

	// check destination
	if (!inputAt(destination.id)) {
		D_IO((" -> the destination isn't referring to one of our inputs !\n"));
		return;
	}

	// push a data status event onto the queue
	media_timed_event event(atPerformanceTime,
							BTimedEventQueue::B_DATA_STATUS,
							0, BTimedEventQueue::B_NO_CLEANUP,
							status, static_cast<int64>(destination.id), 0);
	EventQueue()->AddEvent(event);
}

// - (internal)
void
VSTFilterNode::_initInputs() {
	D_IO(("VSTFilterNode::_initInputs()\n"));

	int32 inputNum = 0;

	for (int32 i = 0; i < m_plugIn->countInputs(); i += 2) {

		// mono input
		if ((m_plugIn->countInputs() % 2)
		 && (i == (m_plugIn->countInputs() - 1))) {
			char name[B_MEDIA_NAME_LENGTH];
			if (inputNum) {
				sprintf(name, "%s Mono Input %ld", Name(), inputNum + 1);
			}
			else {
				sprintf(name, "%s Mono Input", Name());
			}
			addInput(new VSTInput(name, 0, Node(), kVstPinIsActive));
			break;
		}

		// stereo input
		char name[B_MEDIA_NAME_LENGTH];
		if (inputNum) {
			sprintf(name, "%s Stereo Input %ld", Name(), inputNum + 1);
		}
		else {
			sprintf(name, "%s Stereo Input", Name());
		}
		addInput(new VSTInput(name, i, Node(), kVstPinIsActive | kVstPinIsStereo));
		if (m_plugIn->canMono()) {
			// create an alternate mono input
			char name[B_MEDIA_NAME_LENGTH];
			if (inputNum) {
				sprintf(name, "%s Mono Input %ld", Name(), inputNum + 1);
			}
			else {
				sprintf(name, "%s Mono Input", Name());
			}
			addInput(new VSTInput(name, i + 1, Node(), kVstPinIsActive), true);
		}
		inputNum++;
	}
}

// # BBufferProducer
status_t
VSTFilterNode::GetNextOutput(
	int32 *cookie,
	media_output *outOutput) {
	D_IO(("VSTFilterNode::GetNextOutput(%ld)\n", *cookie));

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

	// increment cookie to point to next input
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
VSTFilterNode::EnableOutput(
	const media_source &source,
	bool enabled,
	int32 *_deprecated_) {
	D_IO(("VSTFilterNode::EnableOutput()\n"));

	VSTOutput *output = outputAt(source.id);
	if (!output) {
		D_IO((" -> no output at index %ld\n", source.id));
		return;
	}

	output->setEnabled(enabled);
}

// - (internal)
void
VSTFilterNode::_initOutputs() {
	D_IO(("VSTFilterNode::_initOutputs()\n"));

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
			addOutput(new VSTOutput(name, 0, Node(), kVstPinIsActive));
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

// # BBufferConsumer
status_t
VSTFilterNode::AcceptFormat(
	const media_destination &destination,
	media_format *format) {
	D_FORMAT(("VSTEffect::AcceptFormat()\n"));

	VSTInput *input = inputAt(destination.id);

	// check destination
	if (!input) {
		D_FORMAT((" !! the destination isn't referring to one of our inputs !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	// check media type
	if (format->type != B_MEDIA_RAW_AUDIO) {
		D_FORMAT((" !! the requested media type isn't B_MEDIA_RAW_AUDIO !\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	// prefer floating point input format
	if (format->u.raw_audio.format == media_raw_audio_format::wildcard.format) {
		D_FORMAT((" -> specializing format to B_AUDIO_FLOAT\n"));
		format->u.raw_audio.format = media_raw_audio_format::B_AUDIO_FLOAT;
	}

	// prefer channel count according to the plugins input number
	if (format->u.raw_audio.channel_count == media_raw_audio_format::wildcard.channel_count) {
		D_FORMAT((" -> specializing channel_count to 1\n"));
		format->u.raw_audio.channel_count = input->getChannelCount();
	}
	// else bail
	else if (format->u.raw_audio.channel_count != input->getChannelCount()) {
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
			format->u.raw_audio.frame_rate = VST_PREFERRED_FRAME_RATE;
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
			format->u.raw_audio.buffer_size = VST_PREFERRED_BUFFER_SIZE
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

// # BBufferConsumer
status_t
VSTFilterNode::FormatChanged(
	const media_source &source,
	const media_destination &destination,
	int32 changeTag,
	const media_format &newFormat) {
	D_FORMAT(("VSTFilterNode::FormatChanged()\n"));

	VSTInput *input = inputAt(destination.id);

	if (!input) {
		D_FORMAT((" !! the destination isn't referring to one of our inputs !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	if (!input->isConnectedTo(source)) {
		D_FORMAT((" !! we're not connected to that source !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	if (newFormat.type != B_MEDIA_RAW_AUDIO) {
		D_FORMAT((" !! format type is not B_MEDIA_RAW_AUDIO\n"));
		return B_MEDIA_BAD_FORMAT;
	}

	// require the same frame rate on all inputs & outputs
	if (newFormat.u.raw_audio.frame_rate != getFrameRate()) {
		D_FORMAT((" !! different frame rate than currently used requested !\n"));
		// +++ request format changes on all connected inputs and outputs
		return B_MEDIA_BAD_FORMAT;
	}

	// require the same number of frames per buffer on all inputs & outputs
	if (frames_per_buffer(newFormat.u.raw_audio) != getFramesPerBuffer()) {
		D_FORMAT((" !! different buffer size than currently used requested !\n"));
		// +++ request format changes on all connected inputs and outputs
		return B_MEDIA_BAD_FORMAT;
	}

	input->setFormat(newFormat.u.raw_audio.format);
	input->setChannelCount(newFormat.u.raw_audio.channel_count);
	input->setByteOrder(newFormat.u.raw_audio.byte_order);

	return B_OK;
}

// # BBufferProducer
status_t
VSTFilterNode::FormatSuggestionRequested(
	media_type type,
	int32 quality,
	media_format *format) {
	D_FORMAT(("VSTFilterNode::FormatSuggestionRequested()\n"));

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
VSTFilterNode::FormatProposal(
	const media_source &source,
	media_format *format) {
	D_FORMAT(("VSTFilterNode::FormatProposal()\n"));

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
			format->u.raw_audio.frame_rate = 44100.0f;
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
			format->u.raw_audio.buffer_size = VST_PREFERRED_BUFFER_SIZE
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
VSTFilterNode::FormatChangeRequested(
	const media_source &source,
	const media_destination &destination,
	media_format *format,
	int32 *_deprecated_)
{
	D_FORMAT(("VSTFilterNode::FormatChangeRequested()\n"));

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

// # BBufferConsumer
status_t
VSTFilterNode::Connected(
	const media_source &source,
	const media_destination &destination,
	const media_format &format,
	media_input *outInput) {
	D_CONNECT(("VSTFilterNode::Connected()\n"));

	VSTInput *input = inputAt(destination.id);

	// check destination
	if (!input) {
		D_CONNECT((" -> the destination isn't referring to one of our inputs !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	// check inputs connection state
	if (input->isConnected()) {
		D_CONNECT((" -> already connected !\n"));
		return B_MEDIA_ALREADY_CONNECTED;
	}

	if (isCommonFormatSet()) {
		if (format.u.raw_audio.frame_rate != getFrameRate()) {
			D_CONNECT((" -> hey, that's not the frame rate we negotiated !\n"));
			return B_MEDIA_BAD_FORMAT;
		}
		if (frames_per_buffer(format.u.raw_audio) != getFramesPerBuffer()) {
			D_CONNECT((" -> hey, that's not the buffer size we negotiated !\n"));
			return B_MEDIA_BAD_FORMAT;
		}
	}

	// initialize input
	connectInput(input, source, format);
	*outInput = input->getInput();

	// update processing latency
	_updateLatency();

	return B_OK;
}

// # BBufferConsumer
void
VSTFilterNode::Disconnected(
	const media_source &source,
	const media_destination &destination) {
	D_CONNECT(("VSTFilterNode::Disconnected()\n"));

	VSTInput *input = inputAt(destination.id);

	// check destination
	if (!input) {
		D_CONNECT((" -> the destination isn't referring to one of our inputs !\n"));
		return;
	}

	// check source
	if (!input->isConnectedTo(source)) {
		D_CONNECT((" -> we were not connected to that source !\n"));
		return;
	}

	disconnectInput(input);

	// update processing latency
	_updateLatency();
}

// # BBufferProducer
status_t
VSTFilterNode::PrepareToConnect(
	const media_source &source,
	const media_destination &destination,
	media_format *format,
	media_source *outSource,
	char *outName)
{
	D_CONNECT(("VSTFilterNode::PrepareToConnect()\n"));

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
VSTFilterNode::Connect(
	status_t status,
	const media_source &source,
	const media_destination &destination,
	const media_format &format,
	char *ioName) {
	D_CONNECT(("VSTFilterNode::Connect()\n"));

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
VSTFilterNode::Disconnect(
	const media_source &source,
	const media_destination &destination) {
	D_CONNECT(("VSTFilterNode::Disconnect()\n"));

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

// # BBufferConsumer
status_t
VSTFilterNode::GetLatencyFor(
	const media_destination &destination,
	bigtime_t *outLatency,
	media_node_id *outTimeSource) {
	D_TIMING(("VSTFilterNode::GetLatencyFor()\n"));

	// check destination
	if (!inputAt(destination.id)) {
		D_TIMING((" -> the destination isn't referring to one of our inputs !\n"));
		return B_MEDIA_BAD_DESTINATION;
	}

	// since the latency does not differ between inputs,
	// we ignore the destination argument
	*outTimeSource = TimeSource()->ID();
	*outLatency = EventLatency() + SchedulingLatency();
	D_TIMING((" -> returning %ld\n", *outLatency));

	return B_OK;
}

// # BBufferProducer
status_t
VSTFilterNode::GetLatency(
	bigtime_t *outLatency) {
	D_TIMING(("VSTFilterNode::GetLatency()\n"));

	*outLatency = EventLatency() + SchedulingLatency();
	D_TIMING((" -> returning %ld\n", *outLatency));

	return B_OK;
}

// # BBufferProducer
void
VSTFilterNode::LatencyChanged(
	const media_source &source,
	const media_destination &destination,
	bigtime_t newLatency,
	uint32 flags) {
	D_TIMING(("VSTFilterNode::LatencyChanged()\n"));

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
VSTFilterNode::LateNoticeReceived(
	const media_source &source,
	bigtime_t howLate,
	bigtime_t atPerformanceTime) {
	D_TIMING(("VSTFilterNode::LateNoticeReceived()\n"));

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

	// pass the buck, since this node doesn't schedule buffer
	// production
	VSTInput *input = getFirstConnectedInput();
	while (input) {
		NotifyLateProducer(input->getInput().source,
						   howLate, atPerformanceTime);
		input = input->getNextConnected();
	}
}

// - (internal)
void
VSTFilterNode::_updateLatency() {
	D_TIMING(("VSTFilterNode::_updateLatency()\n"));

	// update event latency & inform producers about the change
	SetEventLatency(getDownstreamLatency() + getProcessingLatency());
	D_TIMING((" -> LATENCIES:\n\tprocessing: %12Ld\n\tdownstream: %12Ld\n\tscheduling: %12Ld\n\tevent:      %12Ld\n",
			  getProcessingLatency(), getDownstreamLatency(),
			  SchedulingLatency(), EventLatency()));
	VSTInput *input = getFirstConnectedInput();
	while (input) {
		SendLatencyChange(input->getInput().source,
						  input->getInput().destination,
						  EventLatency() + SchedulingLatency());
		input = input->getNextConnected();
	}
}

// # VSTNode
bigtime_t
VSTFilterNode::estimateProcessingLatency() {
	D_TIMING(("VSTFilterNode::estimateProcessingLatency()\n"));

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
VSTFilterNode::AdditionalBufferRequested(
	const media_source &source,
	media_buffer_id	previousBufferID,
	bigtime_t previousTime,
	const media_seek_tag *previousTag) {
	D_BUFFER(("VSTFilterNode::AdditionalBufferRequested()\n"));

	if (!outputAt(source.id)) {
		D_BUFFER((" -> the source isn't referring to one of our outputs !\n"));
		return;
	}

	/*** real functionality goes here ***/
}

// # BBufferConsumer
void
VSTFilterNode::BufferReceived(
	BBuffer* buffer) {
	D_BUFFER(("----------------------------------------------------------\n"));
	D_BUFFER(("VSTFilterNode::BufferReceived(%p)\n", buffer ? buffer->Data() : 0));
	D_BUFFER((" -> at %Ld (to be handled at %Ld)\n",
			  TimeSource()->Now(),
			  buffer->Header()->start_time - EventLatency() - SchedulingLatency()));

	// if we received a parameter buffer, apply and recycle directly
	if (buffer->Header()->type == B_MEDIA_PARAMETERS) {
		ApplyParameterData(buffer->Data(), buffer->SizeUsed());
		D_BUFFER((" -> parameter buffer received and applied\n"));
		buffer->Recycle();
		return;
	}

	// if we are in offline mode and have all needed buffers, send directly
	if (RunMode() == B_OFFLINE) {
		// +++ nyi
	}

	// check destination
	VSTInput *input = inputAt(buffer->Header()->destination);
	if (!input) {
		D_BUFFER((" -> the destination isn't referring to one of our inputs !\n"));
		buffer->Recycle();
		return;
	}

	// check the time-source
	if (buffer->Header()->time_source != TimeSource()->ID()) {
		D_BUFFER((" -> the buffers time-source isn't the same as ours !\n"));
	}

	// push a buffer event on the event queue
	media_timed_event event(buffer->Header()->start_time,
							BTimedEventQueue::B_HANDLE_BUFFER,
							buffer,
							BTimedEventQueue::B_RECYCLE_BUFFER);
	if (EventQueue()->AddEvent(event) != B_OK) {
		D_BUFFER((" -> could not add buffer event to queue !\n"));
		buffer->Recycle();
		return;
	}
}

// # BBufferProducer
status_t
VSTFilterNode::SetBufferGroup(
	const media_source &source,
	BBufferGroup *group) {
	D_BUFFER(("VSTFilterNode::SetBufferGroup()\n"));

	VSTOutput *output = outputAt(source.id);

	if (!output) {
		D_BUFFER((" -> the source isn't referring to one of our outputs !\n"));
		return B_MEDIA_BAD_SOURCE;
	}

	output->setBufferGroup(group);

	return B_ERROR;
}

// - (internal)
void
VSTFilterNode::_handleBuffer(
	BBuffer *buffer) {
	D_BUFFER(("VSTFilterNode::_handleBuffer()\n"));

	if ((RunState() != B_STARTED)
	 || (!outputAt(0)->isAnyConnected())
	 || (!outputAt(0)->isAnyEnabled())
	 || (m_plugIn->isMuted())) {
		buffer->Recycle();
		return;
	}
	if (_prepareBuffers(buffer) == B_OK) {
		_processBuffers(buffer->Header()->start_time);
	}
	else {
		buffer->Recycle();
	}
}

// - (internal)
status_t
VSTFilterNode::_prepareBuffers(
	BBuffer *buffer) {
	D_BUFFER(("VSTFilterNode::_prepareBuffers()\n"));

	// find the input for which the buffer is destinated; this will be the input
	// the others have to sync to
	VSTInput *primaryInput = inputAt(buffer->Header()->destination);
	if (!primaryInput) {
		return B_MEDIA_BAD_DESTINATION;
	}
	primaryInput->setBuffer(buffer);

	// +++ handle buffers for other inputs

	return B_OK;
}

// - (internal)
void
VSTFilterNode::_processBuffers(
	bigtime_t startTime) {
	D_BUFFER(("VSTFilterNode::_processBuffers(%Ld)\n", startTime));

	// +++ implemented for one connection only
	int32 bufferCount = inputAt(0)->getBufferData(m_inputBuffers);
	D_BUFFER((" -> buffers filled by Input '%s': %ld\n", m_firstInput->getName(), bufferCount));
	if (bufferCount < m_plugIn->countInputs()) {
		// clone buffer data
		D_BUFFER((" -> clone buffer data (%ld == %ld)\n", bufferCount, bufferCount - 1));
		m_inputBuffers[bufferCount] = m_inputBuffers[bufferCount - 1];
		D_BUFFER((" -> original at %p, clone at %p\n", inData[0], inData[1]));
	}

	// +++ implemented for one connection only
	outputAt(0)->requestBuffer(m_outputBuffers, startTime);

	m_plugIn->process(m_inputBuffers, m_outputBuffers, getFramesPerBuffer(),
					  startTime);

	if (outputAt(0)->isConnected() && outputAt(0)->isEnabled()) {
		BBuffer *buffer = outputAt(0)->getBuffer();
		if (SendBuffer(buffer, outputAt(0)->getOutput().destination) != B_OK) {
			D_BUFFER((" -> buffer not sent to output %ld !\n",
					  outputAt(0)->getID()));
			buffer->Recycle();
		}
	}

	inputAt(0)->recycleBuffer();
}

// END -- VSTFilterNode.cpp --
