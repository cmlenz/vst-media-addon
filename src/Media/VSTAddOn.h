// VSTAddOn.h
//
// * PURPOSE
//	 BMediaAddOn subclass which loads all VST Plugin images
//   it can find in a specific directory, and publishes them
//   as flavors to the MediaRoster. When requested to instan-
//	 tiate a node for a specific flavor, a subclass of VSNode
//	 is created, depending on the type of Plugin.
//
//	* TODO
//	 - Read the plugin directory from settings file
//	 - Store the plugins parameter info etc. in the config
//	   message
//
// * HISTORY
//   c.lenz		21nov99		Begun
//	 c.lenz		05may00		Reducing memory usage by remembering
//							only the flavor_infos
//

#ifndef __VSTAddOn_H__
#define __VSTAddOn_H__

// Media Kit
#include <MediaAddOn.h>
// Storage Kit
#include <Directory.h>
// Support Kit
#include <List.h>
#include <Locker.h>

class AEffect;
class VSTNodeMonitor;

class VSTAddOn :
	public BMediaAddOn {

public:						// Constructor/Destructor

	explicit				VSTAddOn(
								image_id image);

	virtual					~VSTAddOn();

public:						// BMediaAddOn Implementation

	virtual	status_t		InitCheck(
								const char **outFailureText);

	virtual	int32			CountFlavors();

	virtual	status_t		GetFlavorAt(
								int32 flavorNum,
								const flavor_info **outInfo);

	virtual	BMediaNode*		InstantiateNodeFor(
								const flavor_info *info,
								BMessage *config,
								status_t *outError);

	virtual	status_t		GetConfigurationFor(
								BMediaNode *node,
								BMessage *config); // nyi

	virtual	bool			WantsAutoStart()
							{ return false; }

	virtual	status_t		AutoStart(
								int index,
								BMediaNode **outNode,
								int32 *outInternalID,
								bool *outHasMore)
							{ return B_OK; }

public:						// Operations

	status_t				addPlugin(
								BEntry *entry,
								bool notify = false);

	status_t				removePlugin(
								ino_t inode,
								bool notify = false);

private:					// Internal Operations

	void					_fillPluginList();

	void					_freePluginList();

	void					_sortPluginList();

	// function for sorting items in the plugin list
	// by name (not case-sensitive)
	friend int				_compareName(
								const void *lValue,
								const void *rValue);

private:					// Data Members

	BDirectory				m_directory;

	BList					m_plugInList;

	BLocker					m_lock;

	VSTNodeMonitor		   *m_nodeMonitor;

	int32					m_nextPlugID;
};

#endif /*__VSTAddOn_H__*/
