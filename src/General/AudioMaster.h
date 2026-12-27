// AudioMaster.h
//
// * PURPOSE
//	 Singleton class providing a central 'callback' point
//	 for VST Plug-Ins
//
// * HISTORY
//   c.lenz		30dec99		Begun
//

#ifndef __AudioMaster_H__
#define __AudioMaster_H__

// VST SDK
#include "aeffectx.h"

// Kernel Kit
#include <image.h>
// Media Kit
#include <MediaAddOn.h>
// Support Kit
#include <Locker.h>
#include <String.h>

class plug_map_entry;

class AudioMaster {

protected:					// Hidden Ctor/Dtor

							AudioMaster();

							~AudioMaster();

public:						// Plugin Management

	static status_t			registerPlugin(
								AEffect *effect,
								port_id node);

	static status_t			unregisterPlugin(
								AEffect *effect);

	static port_id			getPortFor(
								AEffect *effect);

	static float			getSampleRateFor(
								AEffect *effect);
	static void				setSampleRateFor(
								AEffect *effect,
								float rate);

	static size_t			getBlockSizeFor(
								AEffect *effect);
	static void				setBlockSizeFor(
								AEffect *effect,
								size_t size);

public:						// AudioMaster Callback Function

	static long				callback(
								AEffect *effect,
								long opcode,
								long index,
								long value,
								void *ptr,
								float opt);

	static int32			automate(
								AEffect *effect,
								int32 index,
								float value);

protected:					// Internal Methods

	static AudioMaster	   *getInstance();

	plug_map_entry		   *findEntry(
								AEffect *effect) const;

private:					// Data Members

	BLocker					m_lock;

	BList				   *m_plugMap;

private:					// Singleton Instance

	static AudioMaster	   *s_audioMaster;
};

#endif /*__AudioMaster_H__*/
