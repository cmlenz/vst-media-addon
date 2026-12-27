// VSTAddOn.cpp

#include "VSTAddOn.h"
#include "VSTUtils.h"
#include "VSTNodeMonitor.h"
#include "VSTFilterNode.h"
#include "VSTProducerNode.h"
#include "VSTPlugin.h"
#include "Preferences.h"

// VST SDK
#include "AEffect.h"

// Posix
#include <sys/stat.h>
// Storage Kit
#include <Directory.h>
#include <Entry.h>
#include <FindDirectory.h>
#include <Path.h>
// Support Kit
#include <Autolock.h>
#include <String.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_OPERATION(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)

// -------------------------------------------------------- //
// Instantiation Function
// -------------------------------------------------------- //

extern "C" _EXPORT BMediaAddOn* make_media_addon(
	image_id image) {

	return new VSTAddOn(image);
}

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

VSTAddOn::VSTAddOn(
	image_id image)
	: BMediaAddOn(image),
	  m_nodeMonitor(0),
	  m_nextPlugID(0) {
	D_ALLOC(("VSTAddOn::VSTAddOn()\n"));

	// acquire the plugins directory from the settings file
	char dir[B_PATH_NAME_LENGTH];
	Preferences *prefs = Preferences::getInstance();
	prefs->getPath(dir);
	m_directory.SetTo(dir);

	// find all installed plugins
	_fillPluginList();

	// start watching plugins directory
	m_nodeMonitor = new VSTNodeMonitor(dir, this);
}

VSTAddOn::~VSTAddOn() {
	D_ALLOC(("VSTAddOn::~VSTAddOn()\n"));

	// quit the VSTNodeMonitor looper synchronously
	if (m_nodeMonitor && m_nodeMonitor->QuitRequested()) {
		m_nodeMonitor->Lock();
		m_nodeMonitor->Quit();
		m_nodeMonitor = 0;
	}

	_freePluginList();
}

// -------------------------------------------------------- //
// BMediaAddOn Implementation
// -------------------------------------------------------- //

status_t
VSTAddOn::InitCheck(
	const char **outFailureText) {
	D_HOOK(("VSTAddOn::InitCheck()\n"));

	if (m_directory.InitCheck() != B_OK) {
		return m_directory.InitCheck();
	}

	return B_OK;
}

int32
VSTAddOn::CountFlavors() {
	D_HOOK(("VSTAddOn::CountFlavors()\n"));

	m_lock.Lock();
	int32 count = m_plugInList.CountItems();
	m_lock.Unlock();
	D_HOOK((" -> returning %ld\n", count));

	return count;
}

status_t
VSTAddOn::GetFlavorAt(
	int32 flavorNum,
	const flavor_info **outInfo) {
	D_HOOK(("VSTAddOn::GetFlavorAt(%ld)\n", flavorNum));

	// find the corresponding path in plugin list
	vst_plugin_ref *ref = static_cast<vst_plugin_ref *>
						  (m_plugInList.ItemAt(flavorNum));
	if (!ref) {
		return B_BAD_INDEX;
	}

	if (ref->info) {
		*outInfo = ref->info;
		return B_OK;
	}

	return B_ERROR;
}

BMediaNode *
VSTAddOn::InstantiateNodeFor(
	const flavor_info *info,
	BMessage *config,
	status_t *outError) {
	D_HOOK(("VSTAddOn::InstantiateNodeFor(%ld)\n", info->internal_id));

	// find the corresponding path in plugin list
	vst_plugin_ref *ref = 0;
	for (int32 i = 0; i < m_plugInList.CountItems(); i++) {
		ref = static_cast<vst_plugin_ref *>(m_plugInList.ItemAt(i));
		if (ref && (ref->info->internal_id == info->internal_id)) {
			break;
		}
		ref = 0;
	}

	if (!ref) {
		*outError = B_BAD_INDEX;
		return 0;
	}

	AEffect *effect = 0;
	status_t error = VSTUtils::loadVSTPlugin(ref, &effect);
	if (error) {
		D_HOOK((" -> could not load plugin '%s'\n",
				ref->path.Path()));
		*outError = error;
		return 0;
	}

	VSTPlugin *plugIn = new VSTPlugin(ref);
	VSTNode *node;
	if (plugIn->countInputs() && plugIn->countOutputs()) {
		node = new VSTFilterNode(ref->info->name, plugIn, this,
								 info->internal_id);
	}
	else if (plugIn->countOutputs()) {
		node = new VSTProducerNode(ref->info->name, plugIn, this,
								   info->internal_id);
	}

	return node;
}

status_t VSTAddOn::GetConfigurationFor(
	BMediaNode *node,
	BMessage *config) {
	D_HOOK(("VSTAddOn::GetConfigurationFor()\n"));

	return B_UNSUPPORTED;
}

// -------------------------------------------------------- //
// Operations
// -------------------------------------------------------- //

status_t
VSTAddOn::addPlugin(
	BEntry *entry,
	bool notify) {
	D_OPERATION(("VSTAddOn::addPlugin()\n"));

	status_t error = B_OK;

	// create ref struct
	vst_plugin_ref *ref = new vst_plugin_ref;
	struct stat st;
	if (entry->GetStat(&st) != B_OK) {
		D_OPERATION((" -> couldn't get stat for entry\n"));
		return B_ERROR;
	}
	ref->inode = st.st_ino;
	ref->path = BPath(entry);
	ref->image = 0;
	ref->info = 0;

	// try to find flavor info in settings file
	Preferences *prefs = Preferences::getInstance();
	if (!prefs || !prefs->getPluginInfo(ref->path.Leaf(), &ref->info)) {
		D_OPERATION((" -> plugin not found in settings file\n"));

		// try to load plugin
		AEffect *effect = 0;
		error = VSTUtils::loadVSTPlugin(ref, &effect);
		if (error) {
			D_OPERATION((" -> could not load plugin '%s'\n",
						 ref->path.Path()));
		}

		if (!error) {
			// build the flavor_info struct
			error = VSTUtils::makeFlavorFor(ref->path.Path(), m_nextPlugID++,
										    effect, &ref->info);
			if (error) {
				D_OPERATION((" -> could not make flavor_info for '%s'\n",
							 ref->path.Leaf()));
			}
			else if (prefs) {
				// remember the flavor info in settings file
				prefs->setPluginInfo(ref->path.Leaf(), ref->info);
			}
		}

		// unload add-on
		status_t unloadErr = unload_add_on(ref->image);
		if (unloadErr) {
			D_OPERATION((" -> could not unload image (%s)\n",
						 strerror(unloadErr)));
		}
		else {
			ref->image = 0;
		}
	}
	else {
		ref->info->internal_id = m_nextPlugID++;
	}

	if (!error) {
		// and add it to the list
		m_lock.Lock();
		m_plugInList.AddItem(reinterpret_cast<void *>(ref));
		_sortPluginList();
		m_lock.Unlock();
	}
	else {
		// discard the ref
		delete ref;
		return error;
	}

	if (notify) {
		// tell the media_addon_server
		status_t notifyErr = NotifyFlavorChange();
		if (notifyErr) {
			D_OPERATION((" -> could not notify roster\n",
						 strerror(notifyErr)));
		}
	}

	return B_OK;
}

status_t
VSTAddOn::removePlugin(
	ino_t inode,
	bool notify) {
	D_OPERATION(("VSTAddOn::removePlugin(%Ld)\n", inode));

	// find the inode in the list
	BAutolock lock(&m_lock);
	for (int32 i = 0; i < m_plugInList.CountItems(); i++) {
		vst_plugin_ref *ref = static_cast<vst_plugin_ref *>
							  (m_plugInList.ItemAt(i));
		if (!ref) {
			return B_ERROR;
		}
		if (ref->inode == inode) {
			if (!m_plugInList.RemoveItem(i)) {
				D_OPERATION((" -> could not remove item from list!\n"));
				return B_ERROR;
			}
			Preferences *prefs = Preferences::getInstance();
			if (prefs) {
				prefs->removePluginSettings(ref->path.Leaf());
			}
			delete ref;
			break;
		}
	}
	_sortPluginList();

	if (notify) {
		// tell the media_addon_server
		status_t notifyErr = NotifyFlavorChange();
		if (notifyErr) {
				D_OPERATION((" -> could not notify roster\n",
							 strerror(notifyErr)));
		}
	}

	return B_OK;
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

void
VSTAddOn::_fillPluginList() {
	D_INTERNAL(("VSTAddOn::_fillPluginList()\n"));

	// prepare the plugins directory
	status_t error = m_directory.InitCheck();
	if (!error) {
		if (m_directory.Rewind() != B_OK) {
			D_INTERNAL((" -> couldn't rewind directoy!\n"));
		}
	}

	while (!error) {
		// get next entry in plugin dir
		BEntry entry;
		error = m_directory.GetNextEntry(&entry, true);
		if (error) {
			break;
		}

		status_t addError = addPlugin(&entry);
		if (addError) {
			D_INTERNAL((" -> could not add plugin\n"));
		}
	}

	_sortPluginList();
}

void
VSTAddOn::_freePluginList() {
	D_INTERNAL(("VSTAddOn::_freePluginList()\n"));

	m_lock.Lock();
	while (m_plugInList.CountItems() > 0) {
		vst_plugin_ref *ref = static_cast<vst_plugin_ref *>
							  (m_plugInList.RemoveItem((int32)0));
		if (ref) {
			if (ref->info) {
				delete [] ref->info->name;
				delete [] ref->info->info;
				delete [] ref->info->in_formats;
				delete [] ref->info->out_formats;
				delete ref->info;
			}
			delete ref;
		}
	}
	m_lock.Unlock();
}

void
VSTAddOn::_sortPluginList() {
	D_INTERNAL(("VSTAddOn::_sortPluginList()\n"));

	m_lock.Lock();
	m_plugInList.SortItems(_compareName);
	for (int32 i = 0; i < m_plugInList.CountItems(); i++) {
		vst_plugin_ref *ref = static_cast<vst_plugin_ref *>
							  (m_plugInList.ItemAt(i));
		if (ref && ref->info) {
			ref->info->internal_id = i;
		}
	}
	m_lock.Unlock();
}

int
_compareName(
	const void *lValue,
	const void *rValue) {
	D_INTERNAL(("VSTAddOn::_compareName()\n"));

	int returnValue = 0;
	const vst_plugin_ref *lRef = *(reinterpret_cast<const vst_plugin_ref* const*>
										(reinterpret_cast<const void* const*>(lValue)));
	const vst_plugin_ref *rRef = *(reinterpret_cast<const vst_plugin_ref* const*>
										(reinterpret_cast<const void* const*>(rValue)));
	BString lString = lRef->info->name;
	lString.ToUpper();
	BString rString = rRef->info->name;
	rString.ToUpper();
	if (lString < rString) {
		returnValue = -1;
	}
	else if (lString > rString) {
		returnValue = 1;
	}
	return returnValue;
}

// END -- VSTAddOn.cpp --
