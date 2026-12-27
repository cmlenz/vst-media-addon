// VSTInput.h
//
// * PURPOSE
//	 wrapper class for the media_input struct and then some
//
// * HISTORY
//   c.lenz		04jan00		Begun
//

#ifndef __VSTInput_H__
#define __VSTInput_H__

// Media Kit
#include <MediaNode.h>

class VSTInput {

public:						// *** ctor/dtor

							VSTInput(
								const char *name,
								int32 id,
								media_node node,
								int32 flags = 0);

							~VSTInput();

public:						// *** general accessors

	// returns reference to the media_input struct
	media_input			   &getInput()
							{ return m_input; }

	// returns this inputs ID
	int32					getID() const
							{ return m_input.destination.id; }

	const char			   *getName() const
							{ return m_input.name; }

	media_raw_audio_format &getAudioFormat()
							{ return m_input.format.u.raw_audio; }

public:						// *** General Operations

	void					init(
								uint32 framesPerBuffer);

public:						// *** Latency Management

	bigtime_t				getConversionLatency() const
							{ return m_conversionLatency; }

public:						// *** Connection State

	bool					isConnected() const
							{ return (m_input.source != media_source::null); }

	bool					isConnectedTo(
								media_source source) const
							{ return (m_input.source == source); }

	void					connectTo(
								const media_source &source,
								const media_format &format);

	void					disconnect();

	// returns true if any of the inputs after this is connected
	bool					isAnyConnected() const;

	// returns true if all of the inputs after this are connected
	bool					isAllConnected() const;

public:						// *** Producer Data Status

	int32					getDataStatus() const
							{ return m_dataStatus; }

	void					setDataStatus(
								int32 status)
							{ m_dataStatus = status; }

public:						// *** Linked List Traversion

	// access to next input in the linked list, 0 if this is the last
	VSTInput			   *getNextInput() const
							{ return m_next; }
	void					setNextInput(
								VSTInput *next)
							{ m_next = next; }

	VSTInput			   *getAlternateInput() const
							{ return m_alternate; }
	void					setAlternateInput(
								VSTInput *alternate);

	// tries to find the input with the given ID, returns 0 if none is found
	VSTInput			   *findInput(
								int32 id);

	// returns the first connected input in the list, also itself
	// ! this only makes sense on the root
	VSTInput			   *getFirstConnected();

	// returns the next connected input, 0 if there is none
	VSTInput			   *getNextConnected() const;

	// returns the next free input, 0 if there is none
	VSTInput			   *getNextFree() const;

public:						// Format Access

	uint32					getFormat() const
							{ return m_input.format.u.raw_audio.format; }

	void					setFormat(
								uint32 format)
							{ m_input.format.u.raw_audio.format = format; }

	uint32					getChannelCount() const
							{ return m_input.format.u.raw_audio.channel_count; }

	void					setChannelCount(
								uint32 count)
							{ m_input.format.u.raw_audio.channel_count = count; }

	uint32					getByteOrder() const
							{ return m_input.format.u.raw_audio.byte_order; }

	void					setByteOrder(
								uint32 byteOrder)
							{ m_input.format.u.raw_audio.byte_order = byteOrder; }

	uint32					getBufferSize() const
							{ return m_input.format.u.raw_audio.buffer_size; }

public:						// *** Buffers

	void					prepareBuffer(
								size_t framesPerBuffer);

	void					addBuffer(
								BBuffer *buffer,
								bigtime_t startTime,
								bigtime_t endTime);

	void					setBuffer(
								BBuffer *buffer);

	bool					hasBuffer() const
							{ return m_hasBuffer; }

	// returns the number of buffers assigned
	int32					getBufferData(
								float **data);

	void					recycleBuffer();

private:					// Internal Operations

	void					_allocInternalBuffers(
								uint32 framesPerBuffer);

	void					_freeInternalBuffers();

	void					_initInternalBuffers(
								float value = 0.0f);

	bool					_convertBuffers(
								void *source,
								float **destination,
								uint32 numFrames);

	void					_estimateConversionLatency();

private:					// *** Data Members

	media_input				m_input;
	int32					m_dataStatus;
	bigtime_t				m_conversionLatency;

	VSTInput			   *m_next;
	VSTInput			   *m_alternate;

	// contains the converted & aligned buffer data
	// must be as large as the current 'sync-input', as set in the
	// prepareBuffer() method
	// the number of internal buffers is the formats channel_count
	float				  **m_internalBuffers;
	uint32					m_internalBufferSize;

	// Indicates whether the input was assigned a buffer, either real
	// or empty
	bool					m_hasBuffer;

	// Is set to true when the original buffer received had to be copied
	// and has already been recycled
	bool					m_copyNeeded;

	// pointer to the data of the original buffer received; this will only
	// be valid if m_copyNeeded is false !
	BBuffer				   *m_originalBuffer;
};

#endif /* __VSTInput_H__ */
