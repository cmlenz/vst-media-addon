// VSTNode.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		04oct00		Begun

#ifndef __VSTNode_H__
#define __VSTNode_H__

#include "VSTDefs.h"
#include "VSTInput.h"
#include "VSTOutput.h"

// VST SDK
#include "aeffectx.h"

// Media Kit
#include <Controllable.h>
#include <MediaEventLooper.h>

class VSTPlugin;
class BMediaAddOn;

class VSTNode :	public BControllable,
				public BMediaEventLooper {

public:						// Constants

	static const uint32		VST_PREFERRED_BUFFER_SIZE;

	static const float		VST_PREFERRED_FRAME_RATE;

public:						// Constructor/Destructor

							VSTNode(
								const char *name,
								VSTPlugin *plugIn,
								BMediaAddOn *addOn = 0,
								int32 internalID = 0);

	virtual					~VSTNode();

public:						// Basic Implementation

	// BMediaNode
	BMediaAddOn*			AddOn(
								int32 *outInternalID) const;

protected:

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

	virtual void			started(
								bigtime_t time)
							{ }
	virtual void			stopped(
								bigtime_t time)
							{ }

protected:					// Parameter Handling

	// BControllable
	virtual status_t		GetParameterValue(
								int32 id,
								bigtime_t* outLastChangeTime,
								void* outValue,
								size_t* ioSize);
	virtual void			SetParameterValue(
								int32 id,
								bigtime_t changeTime,
								const void* value,
								size_t size);
	virtual status_t		StartControlPanel(
								BMessenger *outMessenger);

private:

	// internal
	void					_initParameters();

protected:					// Midi Handling

	void					addMidiEvent(
								const uchar bytes[3],
								bigtime_t eventTime,
								bigtime_t bufferStartTime);

	void					allocEventList(
								int32 maxCount);

	void					freeEventList();

	void					initEventList(
								int32 eventType);

protected:					// Input/Output Management

	void					addInput(
								VSTInput *input,
								bool alternate = false);
	void					connectInput(
								VSTInput *input,
								const media_source &source,
								const media_format &format);
	void					disconnectInput(
								VSTInput *input);
	VSTInput *				getFirstConnectedInput() const;
	bool					isAnyInputConnected() const
							{ return m_firstInput->isAnyConnected(); }
	VSTInput *				inputAt(
								int32 index) const
							{ return m_firstInput ? m_firstInput->findInput(index) : 0; }

	void					addOutput(
								VSTOutput *output);
	void					connectOutput(
								VSTOutput *output,
								const media_destination &destination,
								const media_format &format);
	void					disconnectOutput(
								VSTOutput *output);
	VSTOutput *				getFirstConnectedOutput() const;
	bool					isAnyOutputConnected() const
							{ return m_firstOutput->isAnyConnected(); }
	VSTOutput *				outputAt(
								int32 index) const
							{ return m_firstOutput ? m_firstOutput->findOutput(index) : 0; }

protected:					// Format Management

	float					getFrameRate() const
							{ return m_frameRate; }
	int32					getFramesPerBuffer() const
							{ return m_framesPerBuffer; }

	bool					isCommonFormatSet() const;
	void					resetCommonFormat();
	void					setCommonFormat(
								const media_multi_audio_format &format);

protected:					// Latency Management

	bigtime_t				getConversionLatency() const;

	bigtime_t				getDownstreamLatency();
	bool					setDownstreamLatencyFor(
								VSTOutput *output,
								bigtime_t latency);

	virtual	bigtime_t		estimateProcessingLatency() = 0;

	bigtime_t				getProcessingLatency();

protected:					// Data Members

	// a wrapper object for the actual plugin
	VSTPlugin			   *m_plugIn;

	// arrays for holding the input & output buffers
	// +++ should point to the same array if we're set to the same format
	// on all inputs & outputs
	float				  **m_inputBuffers;
	float				  **m_outputBuffers;

	// start time of next buffer
	bigtime_t				m_nextStartTime;

	VstEvents			   *m_events;

private:					// Data Members

	// add-on info
	BMediaAddOn			   *m_addOn;
	int32					m_internalID;

	// linked lists of inputs & outputs
	VSTInput			   *m_firstInput;
	VSTOutput			   *m_firstOutput;

	// common format
	float					m_frameRate;
	int32					m_framesPerBuffer;

	// latencies
	bigtime_t				m_processingLatency;
	bool					m_processingLatencyDirty;
	bigtime_t				m_downstreamLatency;
	bool					m_downstreamLatencyDirty;

	// midi
	int32					m_maxEvents;
};

#endif /* __VSTNode_H__ */
