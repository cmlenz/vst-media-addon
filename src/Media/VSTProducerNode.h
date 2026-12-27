// VSTProducerNode.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		21nov99		Begun

#ifndef __VSTProducerNode_H__
#define __VSTProducerNode_H__

#include "VSTNode.h"

// VST SDK
#include "aeffectx.h"

// Media Kit
#include <BufferProducer.h>

class VSTPlugin;
class VSTInput;
class VSTOutput;

// Media Kit
class BBuffer;
class BBufferGroup;
class BMediaAddOn;


class VSTProducerNode : public VSTNode,
						public BBufferProducer {

public:						// Constructor/Destructor

							VSTProducerNode(
								const char *name,
								VSTPlugin *plugIn,
								BMediaAddOn *addOn = 0,
								int32 internalID = 0);

	virtual					~VSTProducerNode();

protected:					// Basic Implementation

	// BMediaNode
	virtual void			NodeRegistered();

public:

	// BMediaNode
	virtual status_t		HandleMessage(
								int32 code,
								const void *data,
								size_t size);

protected:

	// BMediaEventLooper
	virtual void			HandleEvent(
								const media_timed_event* event,
								bigtime_t howLate,
								bool realTimeEvent = false);

	// VSTNode
	virtual void			started(
								bigtime_t time);
	virtual void			stopped(
								bigtime_t time);

protected:					// Input/Output Management

	// BBufferProducer
	virtual status_t		GetNextOutput(
								int32 *cookie,
								media_output *outOutput);
	virtual status_t		DisposeOutputCookie(
								int32 cookie)
							{ return B_OK; }
	virtual void			EnableOutput(
								const media_source &source,
								bool enabled,
								int32 *_deprecated_);

private:

	// internal
	void					_initOutputs();

protected:					// Format Negotiations

	// BBufferProducer
	virtual status_t		FormatSuggestionRequested(
								media_type type,
								int32 quality,
								media_format *format);
	virtual status_t		FormatProposal(
								const media_source &source,
								media_format *format);
	virtual status_t		FormatChangeRequested(
								const media_source &source,
								const media_destination &destination,
								media_format *ioFormat,
								int32 *_deprecated_);

protected:					// Connecting

	// BBufferProducer
	virtual status_t		PrepareToConnect(
								const media_source &source,
								const media_destination &destination,
								media_format *format,
								media_source *outSource,
								char *outName);
	virtual void			Connect(
								status_t status,
								const media_source &source,
								const media_destination &destination,
								const media_format &format,
								char *ioName);
	virtual void			Disconnect(
								const media_source &source,
								const media_destination &destination);

protected:					// Timing & Latency

	// BBufferProducer implementation
	virtual status_t		GetLatency(
								bigtime_t *outLatency);
	virtual void			LatencyChanged(
								const media_source &source,
								const media_destination &destination,
								bigtime_t newLatency,
								uint32 flags);
	virtual void			LateNoticeReceived(
								const media_source &source,
								bigtime_t howLate,
								bigtime_t atPerformanceTime);

private:

	// internal
	void					_updateLatency();

	// VSTNode implementation
	bigtime_t				estimateProcessingLatency();

protected:					// Buffer Handling

	// BBufferProducer
	virtual status_t		SetBufferGroup(
								const media_source &source,
								BBufferGroup *group);
	virtual void			AdditionalBufferRequested(
								const media_source &source,
								media_buffer_id	previousBufferID,
								bigtime_t previousTime,
								const media_seek_tag *previousTag);

private:

	// internal
	void					_produceBuffer(
								bigtime_t startTime);
};

#endif /* __VSTProducerNode_H__ */
