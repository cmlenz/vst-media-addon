// VSTFilterNode.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		21nov99		Begun

#ifndef __VSTFilterNode_H__
#define __VSTFilterNode_H__

#include "VSTNode.h"

// VST SDK
#include "aeffectx.h"

// Media Kit
#include <BufferProducer.h>
#include <BufferConsumer.h>

class VSTPlugin;
class VSTInput;
class VSTOutput;

// Media Kit
class BBuffer;
class BBufferGroup;
class BMediaAddOn;


class VSTFilterNode : public VSTNode,
					  public BBufferConsumer,
					  public BBufferProducer {

public:						// Constructor/Destructor

							VSTFilterNode(
								const char *name,
								VSTPlugin *plugIn,
								BMediaAddOn *addOn = 0,
								int32 internalID = 0);

	virtual					~VSTFilterNode();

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

protected:					// Input/Output Management

	// BBufferConsumer
	virtual status_t		GetNextInput(
								int32 *cookie,
								media_input *outInput);
	virtual void			DisposeInputCookie(
								int32 cookie)
							{ /* does nothing */ }
	virtual void			ProducerDataStatus(
								const media_destination& destination,
								int32 status,
								bigtime_t tpWhen);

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
	void					_initInputs();
	void					_initOutputs();

protected:					// Format Negotiations

	// BBufferConsumer
	virtual status_t		AcceptFormat(
								const media_destination &destination,
								media_format *format);
	virtual status_t		FormatChanged(
								const media_source &source,
								const media_destination &destination,
								int32 changeTag,
								const media_format &newFormat);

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

	// BBufferConsumer
	virtual status_t		Connected(
								const media_source &source,
								const media_destination &destination,
								const media_format &format,
								media_input *outInput);
	virtual void			Disconnected(
								const media_source &source,
								const media_destination &destination);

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

	// BBufferConsumer inplementation
	virtual status_t		GetLatencyFor(
								const media_destination &destination,
								bigtime_t *outLatency,
								media_node_id *outTimeSource);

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

	// BBufferConsumer
	virtual void			BufferReceived(
								BBuffer *buffer);

	// BBufferProducer
	virtual status_t		SetBufferGroup(
								const media_source &source,
								BBufferGroup *group);
	virtual void			AdditionalBufferRequested(
								const media_source &source,
								media_buffer_id	previousBufferID,
								bigtime_t previousTime,
								const media_seek_tag *previousTag);

private:					// Internal Operations

	// internal
	void					_handleBuffer(
								BBuffer *buffer);

	status_t				_prepareBuffers(
								BBuffer *buffer);
	void					_processBuffers(
								bigtime_t startTime);
};

#endif /* __VSTFilterNode_H__ */
