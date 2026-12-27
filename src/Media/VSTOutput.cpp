// VSTOutput.cpp

#include "VSTOutput.h"
#include "ConversionUtils.h"
#include "SoundUtils.h"

// VST SDK
#include "aeffectx.h"

// Standard C Library
#include <errno.h>
#include <string.h>
// Media Kit
#include <Buffer.h>
#include <BufferGroup.h>
// Support Kit
#include <Debug.h>

// Debugging Macros
#define D_METHOD(x) //PRINT (x)
#define D_ALLOC(x) //PRINT (x)
#define D_CONNECT(x) //PRINT (x)
#define D_INTERNAL(x) //PRINT (x)
#define D_TIMING(x) //PRINT (x)
#define D_BUFFER(x) //PRINT (x)

// default timeout for buffer requests, in microsecs
#define REQUEST_BUFFER_TIMEOUT 10000

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

VSTOutput::VSTOutput(
	const char *name,
	int32 id,
	media_node node,
	int32 flags)
	: m_reservedFor(media_destination::null),
	  m_enabled(true),
	  m_downstreamLatency(0LL),
	  m_conversionLatency(0LL),
	  m_next(0),
	  m_internalBufferSize(0),
	  m_bufferGroup(0),
	  m_ownBuffers(true) {
	D_ALLOC(("VSTOutput::VSTOutput(%s, %ld)\n", name, id));

	strcpy(m_output.name, name);
	m_output.node = node;

	m_output.source.port = node.port;
	m_output.source.id = id;
	m_output.destination = media_destination::null;

	m_output.format.type = B_MEDIA_RAW_AUDIO;

	if (flags & kVstPinIsStereo) {
		setChannelCount(2);
	}
	else {
		setChannelCount(1);
	}

	if (!(flags & kVstPinIsActive)) {
		m_enabled = false;
	}
}

VSTOutput::~VSTOutput() {
	D_ALLOC(("VSTOutput::~VSTOutput()\n"));

	init(0);

	if (m_nextBuffer) {
		recycleBuffer();
	}
}

// -------------------------------------------------------- //
// *** General Operations
// -------------------------------------------------------- //

void VSTOutput::init(
	uint32 framesPerBuffer) {
	D_METHOD(("VSTOutput::init(%ld)\n", framesPerBuffer));

	if ((framesPerBuffer != m_internalBufferSize)
	 && (m_internalBufferSize > 0)) {
		_freeInternalBuffers();
	}

	if (framesPerBuffer > 0) {
		_allocInternalBuffers(framesPerBuffer);
	}

	m_internalBufferSize = framesPerBuffer;
	m_nextBuffer = 0;
}

// -------------------------------------------------------- //
// *** Linked List Traversion
// -------------------------------------------------------- //

VSTOutput *VSTOutput::findOutput(
	int32 id) {
	D_METHOD(("VSTOutput::findOutput(%ld)\n", id));

	if (id == m_output.source.id) {
		return this;
	}
	else if (m_next) {
		return m_next->findOutput(id);
	}
	else {
		return 0;
	}
}

VSTOutput *VSTOutput::getFirstConnected() {
	D_METHOD(("VSTOutput::getFirstConnected()\n"));

	if (isConnected()) {
		return this;
	}
	else {
		return getNextConnected();
	}
}

VSTOutput *VSTOutput::getNextConnected() const {
	D_METHOD(("VSTOutput::getNextConnected()\n"));

	VSTOutput *o = getNextOutput();
	while (o) {
		if (o->isConnected()) {
			return o;
		}
		o = o->getNextOutput();
	}
	return 0;
}

VSTOutput *VSTOutput::getNextFree() const {
	D_METHOD(("VSTOutput::getNextFree()\n"));

	VSTOutput *o = getNextOutput();
	while (o) {
		if (!o->isConnected()) {
			return o;
		}
		o = o->getNextOutput();
	}
	return 0;
}

// -------------------------------------------------------- //
// *** Connection State
// -------------------------------------------------------- //

void VSTOutput::connectTo(
	const media_destination &destination,
	const media_format &format) {
	D_CONNECT(("VSTOutput::connectTo()\n"));

	m_output.destination = destination;
	m_output.format.u.raw_audio = format.u.raw_audio;
	m_reservedFor = media_destination::null;

	_estimateConversionLatency();
	setBufferGroup(0);
}

void VSTOutput::disconnect() {
	D_CONNECT(("VSTOutput::disconnect()\n"));

	if (m_bufferGroup) {
		delete m_bufferGroup;
		m_bufferGroup = 0;
	}

	m_output.destination = media_destination::null;
	setFormat(media_raw_audio_format::wildcard.format);
	setByteOrder(media_raw_audio_format::wildcard.byte_order);
	m_enabled = true;
	m_downstreamLatency = 0LL;

	_estimateConversionLatency();
}

bool VSTOutput::isAnyConnected() const {
	D_METHOD(("VSTOutput::isAnyConnected()\n"));

	if (isConnected()) {
		return true;
	}
	else if (m_next) {
		return m_next->isAnyConnected();
	}
	else {
		return false;
	}
}

bool VSTOutput::isAllConnected() const {
	D_METHOD(("VSTOutput::isAllConnected()\n"));

	if (!isConnected()) {
		return false;
	}
	else if (m_next) {
		return m_next->isAllConnected();
	}
	else {
		return true;
	}
}

bool VSTOutput::isAnyEnabled() const {
	D_METHOD(("VSTOutput::isAnyEnabled()\n"));

	if (isEnabled()) {
		return true;
	}
	else if (m_next) {
		return m_next->isAnyEnabled();
	}
	else {
		return false;
	}
}

// -------------------------------------------------------- //
// *** Buffers
// -------------------------------------------------------- //

void VSTOutput::setBufferGroup(
	BBufferGroup *group) {
	D_BUFFER(("VSTOutput::setBufferGroup()\n"));

	if (!group) {
		// passed a NULL pointer -> create our own buffer group
		int32 bufferCount = static_cast<int32>((m_downstreamLatency + m_conversionLatency) /
											   buffer_duration(getAudioFormat()) + 4);
		m_bufferGroup = new BBufferGroup(getBufferSize(), bufferCount);
		if (!m_bufferGroup) {
			D_BUFFER((" -> could not create output BBufferGroup !\n"));
		}
		return;
	}

	if (group == m_bufferGroup) {
		// already using that group
		return;
	}

	if (m_bufferGroup) {
		delete m_bufferGroup;
		m_bufferGroup = 0;
	}
	m_bufferGroup = group;
	return;
}

void VSTOutput::requestBuffer(
	float **data,
	bigtime_t startTime) {
	D_BUFFER(("VSTOutput::requestBuffer(%Ld)\n", startTime));

	if (isConnected()) {
		m_nextBuffer = m_bufferGroup->RequestBuffer(getBufferSize(),
													REQUEST_BUFFER_TIMEOUT);
		if (!m_nextBuffer) {
			D_BUFFER((" -> RequestBuffer() failed (%s) !\n", strerror(errno)));
			return;
		}
		m_nextBuffer->Header()->type = B_MEDIA_RAW_AUDIO;
		m_nextBuffer->Header()->size_used = getBufferSize();
		m_nextBuffer->Header()->start_time = startTime;
	}

	if ((getFormat() == media_raw_audio_format::B_AUDIO_FLOAT)
	 && (getChannelCount() == 1)) {
		D_BUFFER((" -> no conversion necessary, provide pointer into BBuffer->Data()\n"));
		data[getID()] = static_cast<float *>(m_nextBuffer->Data());
	}
	else {
		for (uint32 channel = 0; channel < getChannelCount(); channel++) {
			data[getID() + channel] = m_internalBuffers[channel];
		}
	}
}

BBuffer *VSTOutput::getBuffer() {
	D_BUFFER(("VSTOutput::getBuffer()\n"));

	BBuffer *buffer = m_nextBuffer;

	switch (getFormat()) {
		case media_raw_audio_format::B_AUDIO_UCHAR: {
			float_to_uint8(m_internalBuffers, static_cast<uint8 *>(buffer->Data()),
						   getChannelCount(), m_internalBufferSize);
			break;
		}
		case media_raw_audio_format::B_AUDIO_SHORT: {
			float_to_int16(m_internalBuffers, static_cast<int16 *>(buffer->Data()),
						   getChannelCount(), m_internalBufferSize,
						   getByteOrder());
			break;
		}
		case media_raw_audio_format::B_AUDIO_INT: {
			float_to_int32(m_internalBuffers, static_cast<int32 *>(buffer->Data()),
						   getChannelCount(), m_internalBufferSize,
						   getByteOrder());
			break;
		}
		case media_raw_audio_format::B_AUDIO_FLOAT: {
			if (getChannelCount() > 1) {
				join_channels(m_internalBuffers, static_cast<float *>(buffer->Data()),
							  getChannelCount(), m_internalBufferSize,
							  getByteOrder());
			}
			break;
		}
	}
	m_nextBuffer = 0;

	return buffer;
}

void VSTOutput::recycleBuffer() {
	D_BUFFER(("VSTOutput::recycleBuffer()\n"));

	if (m_nextBuffer) {
		m_nextBuffer->Recycle();
		m_nextBuffer = 0;
	}
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

void VSTOutput::_allocInternalBuffers(
	uint32 framesPerBuffer) {
	D_INTERNAL(("VSTOutput::_allocInternalBuffers(%ld)\n", framesPerBuffer));

	// allocate new buffers
	m_internalBuffers = new float*[getChannelCount()];
	for (uint32 channel = 0; channel < getChannelCount(); channel++) {
		m_internalBuffers[channel] = new float[framesPerBuffer];
	}
}

void VSTOutput::_freeInternalBuffers() {
	D_INTERNAL(("VSTOutput::_freeInternalBuffers()\n"));

	// free internal & rest buffers if necessary
	for (uint32 i = 0; i < getChannelCount(); i++) {
		delete [] m_internalBuffers[i];
	}
	delete [] m_internalBuffers;
}

void VSTOutput::_initInternalBuffers(
	float value) {
	D_INTERNAL(("VSTOutput::_initInternalBuffers()\n"));

	for (uint32 channel = 0; channel < getChannelCount(); channel++) {
		for (uint32 frame = 0; frame < m_internalBufferSize; frame++) {
			m_internalBuffers[channel][frame] = value;
		}
	}
}

bool VSTOutput::_convertBuffers(
	float **source,
	void *destination,
	size_t numFrames) {
	D_INTERNAL(("VSTOutput::_convertBuffer()\n"));

	switch (getFormat()) {
		case media_raw_audio_format::B_AUDIO_FLOAT: {
			if (getChannelCount() > 1) {
				join_channels(source, static_cast<float *>(destination),
							  getChannelCount(), numFrames, getByteOrder());
				return true;
			}
			return false;
		}
		case media_raw_audio_format::B_AUDIO_UCHAR: {
			float_to_uint8(source, static_cast<uint8 *>(destination),
						   getChannelCount(), numFrames);
			return true;
		}
		case media_raw_audio_format::B_AUDIO_SHORT: {
			float_to_int16(source, static_cast<int16 *>(destination),
						   getChannelCount(), numFrames, getByteOrder());
			return true;
		}
		case media_raw_audio_format::B_AUDIO_INT: {
			float_to_int32(source, static_cast<int32 *>(destination),
						   getChannelCount(), numFrames, getByteOrder());
			return true;
		}
		default: {
			return false;
		}
	}
}

void VSTOutput::_estimateConversionLatency() {
	D_TIMING(("VSTInput::getConversionLatency()\n"));

	void *buffer = 0;
	m_conversionLatency = 0LL;

	switch (getFormat()) {
		case media_raw_audio_format::B_AUDIO_FLOAT: {
			if (getChannelCount() > 1) {
				// allocate simulated output buffer
				buffer = reinterpret_cast<void *>
						 (new float[m_internalBufferSize * sizeof(float) * getChannelCount()]);
			}
			break;
		}
		case media_raw_audio_format::B_AUDIO_UCHAR: {
			// allocate simulated output buffer
			buffer = reinterpret_cast<void *>
					 (new uint8[m_internalBufferSize * sizeof(uint8) * getChannelCount()]);
			break;
		}
		case media_raw_audio_format::B_AUDIO_SHORT: {
			// allocate simulated output buffer
			buffer = reinterpret_cast<void *>
					 (new int16[m_internalBufferSize * sizeof(int16) * getChannelCount()]);
			break;
		}
		case media_raw_audio_format::B_AUDIO_INT: {
			// allocate simulated output buffer
			buffer = reinterpret_cast<void *>
					 (new int32[m_internalBufferSize * sizeof(int32) * getChannelCount()]);
			break;
		}
		default: {
		}
	}

	if (buffer) {
		bigtime_t start = system_time();
		_convertBuffers(m_internalBuffers, buffer, m_internalBufferSize);
		m_conversionLatency = system_time() - start;
		D_TIMING((" -> latency measured is %ld,", m_conversionLatency));
		float latency = ceil(static_cast<float>(m_conversionLatency) / 25.0f);
		m_conversionLatency = static_cast<int>(latency) * 25;
		D_TIMING((" rounded up to %ld\n", m_conversionLatency));
	}

	delete [] buffer;
}

// END -- VSTOutput.cpp --
