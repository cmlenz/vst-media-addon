// VSTMidiConsumer.h
//
// * PURPOSE
//
//	* TODO
//
// * HISTORY
//   c.lenz		04oct00		Begun
//

#ifndef __VSTMidiConsumer_H__
#define __VSTMidiConsumer_H__

// Media Kit
#include <MediaDefs.h>
// Midi Kit
#include <MidiConsumer.h>

struct AEffect;

class VSTMidiConsumer :
	public BMidiLocalConsumer {

public:						// Constructor/Destructor

							VSTMidiConsumer(
								const char *name,
								AEffect *effect,
								long category,
								media_node_id nodeID);

public:						// BMidiLocalConsumer Implementation

	virtual void			Data(
								uchar *data,
								size_t length,
								bool atomic,
								bigtime_t time);

private:					// Data Members

	AEffect				   *m_effect;
};

#endif /*__VSTMidiConsumer_H__*/
