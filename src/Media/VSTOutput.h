// VSTOutput.h
//
// * PURPOSE
//	 wrapper class for the media_output struct and then some
//
// * HISTORY
//   c.lenz		04jan00		Begun
//

#ifndef __VSTOutput_H__
#define __VSTOutput_H__

// Media Kit
#include <MediaNode.h>

class VSTOutput {

	friend class VSTNode;

public:						// *** ctor/dtor

							VSTOutput(
								const char *name,
								int32 id,
								media_node node,
								int32 flags = 0);

							~VSTOutput();

public:						// *** general accessors

	// returns reference to the media_input struct
	media_output		   &getOutput()
							{ return m_output; }

	// returns this inputs VST ID
	int32					getID() const
							{ return m_output.source.id; }

	const char			   *getName() const
							{ return m_output.name; }

	media_raw_audio_format &getAudioFormat()
							{ return m_output.format.u.raw_audio; }

public:						// *** Linked List Traversion

	// returns next output in the linked list, 0 if this is the last
	VSTOutput			   *getNextOutput() const
							{ return m_next; }

	// sets pointer to the next output
	void					setNextOutput(
								VSTOutput *next)
							{ m_next = next; }

	// tries to find the output with the given VST ID, returns 0 if none is found
	VSTOutput			   *findOutput(
								int32 id);

	// returns the first connected output, also itself
	// ! this only makes sense with the root output
	VSTOutput			   *getFirstConnected();

	// returns the next connected output, 0 if there is none
	VSTOutput			   *getNextConnected() const;

	// returns the next free output, 0 if there is none
	VSTOutput			   *getNextFree() const;

public:						// *** General Operations

	void					init(
								uint32 framesPerBuffer);

protected:					// *** Latency Management

	bigtime_t				getDownstreamLatency() const
							{ return m_downstreamLatency; }

	void					setDownstreamLatency(
								bigtime_t latency)
							{ m_downstreamLatency = latency; }

	bigtime_t				getConversionLatency() const
							{ return m_conversionLatency; }

public:						// *** Connection State

	bool					isConnected() const
							{ return (m_output.destination != media_destination::null); }

	bool					isConnectedTo(
								media_destination destination) const
							{ return (m_output.destination == destination); }

	void					connectTo(
								const media_destination &destination,
								const media_format &format);

	void					disconnect();

	// returns true if any of the outputs after this is connected
	bool					isAnyConnected() const;

	// returns true if all of the outputs after this are connected
	bool					isAllConnected() const;

	bool					isReserved() const
							{ return m_reservedFor != media_destination::null; }

	bool					isReservedFor(
								const media_destination &destination) const
							{ return (m_reservedFor.port == destination.port); }

	void					reserveFor(
								const media_destination &destination)
							{ m_reservedFor = destination; }

	void					unreserve()
							{ m_reservedFor = media_destination::null; }

	void					setEnabled(
								bool enabled)
							{ m_enabled = enabled; }

	bool					isEnabled() const
							{ return m_enabled; }

	// returns true if any of the inputs is enabled
	bool					isAnyEnabled() const;

public:						// Format Access

	uint32					getFormat() const
							{ return m_output.format.u.raw_audio.format; }

	void					setFormat(
								uint32 format)
							{ m_output.format.u.raw_audio.format = format; }

	uint32					getChannelCount() const
							{ return m_output.format.u.raw_audio.channel_count; }

	void					setChannelCount(
								uint32 count)
							{ m_output.format.u.raw_audio.channel_count = count; }

	uint32					getByteOrder() const
							{ return m_output.format.u.raw_audio.byte_order; }

	void					setByteOrder(
								uint32 byteOrder)
							{ m_output.format.u.raw_audio.byte_order = byteOrder; }

	uint32					getBufferSize() const
							{ return m_output.format.u.raw_audio.buffer_size; }

	void					setBufferSize(
								uint32 size)
							{ m_output.format.u.raw_audio.buffer_size = size; }

public:						// *** Buffers

	void					setBufferGroup(
								BBufferGroup *group);

	void					requestBuffer(
								float **data,
								bigtime_t startTime);

	BBuffer				   *getBuffer();

	void					recycleBuffer();

private:					// Internal Operations

	void					_allocInternalBuffers(
								uint32 framesPerBuffer);

	void					_freeInternalBuffers();

	void					_initInternalBuffers(
								float value = 0.0f);

	bool					_convertBuffers(
								float **source,
								void *destination,
								uint32 numFrames);

	void					_estimateConversionLatency();

private:					// *** Data Members

	media_output			m_output;
	media_destination		m_reservedFor;
	bool					m_enabled;
	bigtime_t				m_downstreamLatency;
	bigtime_t				m_conversionLatency;

	VSTOutput			   *m_next;

	// contains the converted & aligned buffer data
	// must be as large as the current 'sync-input', as set in the
	// prepareBuffer() method
	// the number of internal buffers is the formats channel_count
	float				  **m_internalBuffers;
	uint32					m_internalBufferSize;

	// the buffer group which has been assigned to the output and
	// whether it's owned by the output
	BBufferGroup		   *m_bufferGroup;
	bool					m_ownBuffers;
	BBuffer				   *m_nextBuffer;
};

#endif /* __VSTOutput_H__ */
