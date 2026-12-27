// VSTInput.cpp

#include "VSTInput.h"
#include "ConversionUtils.h"
#include "SoundUtils.h"

// VST SDK
#include "aeffectx.h"

// Media Kit
#include <Buffer.h>

#include <Debug.h>
#define D_METHOD(x) //PRINT (x)
#define D_ALLOC(x) //PRINT (x)
#define D_INTERNAL(x) //PRINT (x)
#define D_TIMING(x) //PRINT (x)
#define D_BUFFER(x) //PRINT (x)
#define D_PERFORMANCE(x) //PRINT (x)
#define D_TRAVERSE(x) //PRINT (x)

// -------------------------------------------------------- //
// *** ctor/dtor
// -------------------------------------------------------- //

VSTInput::VSTInput(
	const char *name,
	int32 id,
	media_node node,
	int32 flags)
	: m_dataStatus(B_DATA_NOT_AVAILABLE),
	  m_conversionLatency(0LL),
	  m_next(0),
	  m_alternate(0),
	  m_internalBufferSize(0) {
	D_ALLOC(("VSTInput::VSTInput(%s, %ld)\n", name, id));

	strcpy(m_input.name, name);
	m_input.node = node;

	m_input.destination.port = node.port;
	m_input.destination.id = id;
	m_input.source = media_source::null;

	m_input.format.type = B_MEDIA_RAW_AUDIO;

	if (flags & kVstPinIsStereo) {
		setChannelCount(2);
	}
	else {
		setChannelCount(1);
	}
}

VSTInput::~VSTInput() {
	D_ALLOC(("VSTInput::~VSTInput()\n"));

}

// -------------------------------------------------------- //
// *** Linked List Traversion
// -------------------------------------------------------- //

void VSTInput::setAlternateInput(
	VSTInput *input) {
	D_TRAVERSE(("VSTInput::setAlternateInput()\n"));

	m_alternate = input;
	input->m_alternate = this;
}

VSTInput *VSTInput::findInput(
	int32 id) {
	D_TRAVERSE(("VSTInput::findInput(%ld)\n", id));

	if (id == getID()) {
		return this;
	}
	else if (m_next) {
		return m_next->findInput(id);
	}
	else {
		return 0;
	}
}

VSTInput *VSTInput::getFirstConnected() {
	D_TRAVERSE(("VSTInput::getFirstConnected()\n"));

	if (isConnected()) {
		return this;
	}
	else {
		return getNextConnected();
	}
}

VSTInput *VSTInput::getNextConnected() const {
	D_TRAVERSE(("VSTInput::getNextConnected()\n"));

	VSTInput *i = getNextInput();
	while (i) {
		if (i->isConnected()) {
			return i;
		}
		i = i->getNextInput();
	}
	return 0;
}

VSTInput *VSTInput::getNextFree() const {
	D_TRAVERSE(("VSTInput::getNextFree()\n"));

	VSTInput *i = getNextInput();
	while (i) {
		if (!i->isConnected()) {
			return i;
		}
		i = i->getNextInput();
	}
	return 0;
}

// -------------------------------------------------------- //
// *** General Operations
// -------------------------------------------------------- //

void VSTInput::init(
	uint32 framesPerBuffer) {
	D_BUFFER(("VSTInput::init(%ld)\n", framesPerBuffer));

	if ((framesPerBuffer != m_internalBufferSize)
	 && (m_internalBufferSize > 0)) {
		_freeInternalBuffers();
	}

	if (framesPerBuffer > 0) {
		_allocInternalBuffers(framesPerBuffer);
	}

	m_internalBufferSize = framesPerBuffer;
	m_originalBuffer = 0;
	m_hasBuffer = false;
}

// -------------------------------------------------------- //
// *** Connection State
// -------------------------------------------------------- //

void VSTInput::connectTo(
	const media_source &source,
	const media_format &format) {
	D_METHOD(("VSTInput::connectTo()\n"));

	m_input.source = source;
	m_input.format.u.raw_audio = format.u.raw_audio;

	_estimateConversionLatency();

	// take the alternate input out of the list
	if (m_alternate) {
		if (m_alternate->m_next != this) {
			m_next = m_alternate->m_next;
		}
		if (m_alternate->getID() < getID()) {
			m_input.destination.id = m_alternate->getID();
		}
	}
}

void VSTInput::disconnect() {
	D_METHOD(("VSTInput::disconnect()\n"));

	m_input.source = media_source::null;
	setFormat(media_raw_audio_format::wildcard.format);
	setByteOrder(media_raw_audio_format::wildcard.byte_order);

	_estimateConversionLatency();

	// put the alternate input back into the list
	if (m_alternate) {
		if (m_alternate->m_next != this) {
			m_next = m_alternate;
		}
		if (m_alternate->getID() == getID()) {
			m_input.destination.id = m_alternate->getID() + 1;
		}
	}
}

bool VSTInput::isAnyConnected() const {
	D_METHOD(("VSTInput::isAnyConnected()\n"));

	if (isConnected()) {
		return true;
	}
	else if (m_next) {
		return m_next->isConnected();
	}
	else {
		return false;
	}
}

bool VSTInput::isAllConnected() const {
	D_METHOD(("VSTInput::isAllConnected()\n"));

	if (!isConnected()) {
		return false;
	}
	else if (m_next) {
		return m_next->isConnected();
	}
	else {
		return true;
	}
}

// -------------------------------------------------------- //
// *** Buffers
// -------------------------------------------------------- //

void VSTInput::prepareBuffer(
	size_t framesPerBuffer) {
	D_BUFFER(("VSTInput::prepareBuffer()\n"));

	if (framesPerBuffer != m_internalBufferSize) {
		if (m_internalBufferSize > 0) {
			_freeInternalBuffers();
		}
		_allocInternalBuffers(framesPerBuffer);
	}

	if (!isConnected() || (getDataStatus() != B_DATA_AVAILABLE)) {
		// prepare an empty buffer
		D_BUFFER((" -> prepare empty buffer\n"));
		_initInternalBuffers();
		m_copyNeeded = true;
		m_hasBuffer = true;
	}
}

void VSTInput::setBuffer(
	BBuffer *buffer) {
	D_BUFFER(("VSTInput::setBuffer(%p)\n", buffer ? buffer->Data() : 0));

	uint32 numFrames = m_internalBufferSize;

	if (buffer->SizeUsed() < m_input.format.u.raw_audio.buffer_size) {
		D_BUFFER((" !!! buffer is smaller than negotiated !\n"));
		D_BUFFER(("     negotiated: %ld    current: %ld\n",
				  m_input.format.u.raw_audio.buffer_size,
				  buffer->SizeUsed()));
	}

	if (_convertBuffers(buffer->Data(), m_internalBuffers, numFrames)) {
		D_BUFFER((" -> recycle buffer, copied\n"));
		m_copyNeeded = true;
		buffer->Recycle();
	}
	else {
		D_BUFFER((" -> recycle buffer later\n"));
		m_copyNeeded = false;
		m_originalBuffer = buffer;
	}

	m_hasBuffer = true;
}

int32 VSTInput::getBufferData(
	float **data) {
	D_BUFFER(("VSTInput::getBufferData()\n"));

	if (!m_hasBuffer) {
		D_BUFFER((" -> no buffer assigned yet, provide an empty one\n"));
		_initInternalBuffers();
		m_copyNeeded = true;
	}

	if (m_copyNeeded) {
		D_BUFFER((" -> copy NEEDED, provide pointer to internal buffers\n"));
		for (uint32 channel = 0; channel < getChannelCount(); channel++) {
			data[getID() + channel] = m_internalBuffers[channel];
		}
		return getChannelCount();
	}

	D_BUFFER((" -> no copy needed, provide pointer into BBuffer data\n"));
	data[getID()] = static_cast<float *>(m_originalBuffer->Data());
	D_BUFFER((" -> which is %p for ID %ld\n", m_originalBuffer->Data(), getID()));
	return 1;
}

void VSTInput::recycleBuffer() {
	D_BUFFER(("VSTInput::recycleBuffer()\n"));

	if (!m_originalBuffer) {
		D_BUFFER((" -> no buffer cached !\n"));
		return;
	}
	m_originalBuffer->Recycle();
	m_originalBuffer = 0;
	m_hasBuffer = false;
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

void VSTInput::_allocInternalBuffers(
	uint32 framesPerBuffer) {
	D_INTERNAL(("VSTInput::_allocInternalBuffers(%ld)\n", framesPerBuffer));

	// allocate new buffers
	m_internalBuffers = new float*[getChannelCount()];
	for (uint32 channel = 0; channel < getChannelCount(); channel++) {
		m_internalBuffers[channel] = new float[framesPerBuffer];
	}
}

void VSTInput::_freeInternalBuffers() {
	D_INTERNAL(("VSTInput::_freeInternalBuffers()\n"));

	// free internal & rest buffers if necessary
	for (uint32 i = 0; i < getChannelCount(); i++) {
		delete [] m_internalBuffers[i];
	}
	delete [] m_internalBuffers;
}

void VSTInput::_initInternalBuffers(
	float value) {
	D_INTERNAL(("VSTInput::_initInternalBuffers()\n"));

	for (uint32 channel = 0; channel < getChannelCount(); channel++) {
		for (uint32 frame = 0; frame < m_internalBufferSize; frame++) {
			m_internalBuffers[channel][frame] = value;
		}
	}
}

bool VSTInput::_convertBuffers(
	void *source,
	float **destination,
	size_t numFrames) {
	D_INTERNAL(("VSTInput::_convertBuffer()\n"));

	switch (getFormat()) {
		case media_raw_audio_format::B_AUDIO_FLOAT: {
			if (getChannelCount() > 1) {
				D_INTERNAL((" -> float, split channels\n"));
				split_channels(static_cast<float *>(source), destination,
							   getChannelCount(), numFrames, getByteOrder());
				return true;
			}
			D_INTERNAL((" -> float, no conversion necessary\n"));
			return false;
		}
		case media_raw_audio_format::B_AUDIO_UCHAR: {
			D_INTERNAL((" -> uint8, calling uint8_to_float(%ld, %ld)\n",
						getChannelCount(), numFrames));
			uint8_to_float(static_cast<uint8 *>(source), destination,
						   getChannelCount(), numFrames);
			return true;
		}
		case media_raw_audio_format::B_AUDIO_SHORT: {
			D_INTERNAL((" -> int16, calling int16_to_float(%ld, %ld)\n",
						getChannelCount(), numFrames));
			int16_to_float(static_cast<int16 *>(source), destination,
						   getChannelCount(), numFrames, getByteOrder());
			return true;
		}
		case media_raw_audio_format::B_AUDIO_INT: {
			D_INTERNAL((" -> int32, calling int32_to_float(%ld, %ld)\n",
						getChannelCount(), numFrames));
			int32_to_float(static_cast<int32 *>(source), destination,
						   getChannelCount(), numFrames, getByteOrder());
			return true;
		}
		default: {
			return false;
		}
	}
}

void VSTInput::_estimateConversionLatency() {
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
	}

	if (buffer) {
		bigtime_t start = system_time();
		_convertBuffers(buffer, m_internalBuffers, m_internalBufferSize);
		m_conversionLatency = system_time() - start;
		D_TIMING((" -> latency measured is %ld,", m_conversionLatency));
		float latency = ceil(static_cast<float>(m_conversionLatency) / 25.0f);
		m_conversionLatency = static_cast<int>(latency) * 25;
		D_TIMING((" rounded up to %ld\n", m_conversionLatency));
	}

	delete [] buffer;
}

// END -- VSTInput.cpp --
