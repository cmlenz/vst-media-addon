// VSTUtils.h
// * PURPOSE
//
// * HISTORY
//   c.lenz		04feb00		Begun
//

#ifndef __VSTUtils_H__
#define __VSTUtils_H__

// Kernel Kit
#include <image.h>
// Storage Kit
#include <Path.h>

struct AEffect;
struct flavor_info;

struct vst_plugin_ref {
	ino_t					inode;
	BPath					path;
	image_id				image;
	flavor_info	*			info;
};

namespace VSTUtils {

	bool						isVSTPlugin(
									const char *path);

	status_t					loadVSTPlugin(
									vst_plugin_ref *ref,
									AEffect **outEffect);

	status_t					makeFlavorFor(
									const char *path,
									int32 internalID,
									AEffect *effect,
									flavor_info **outInfo);

	char *						makeNameFor(
									const char *path,
									AEffect *effect);

	bool						isSupported(
									AEffect *effect,
									char **outFailureText = 0);
};

#endif /* __VSTUtils_H__ */
