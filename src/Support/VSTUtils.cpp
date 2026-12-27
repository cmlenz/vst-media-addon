// VSTUtils.cpp

#include "VSTUtils.h"
#include "VSTDefs.h"
#include "AudioMaster.h"
#include "AEffect.h"

// Media Kit
#include <MediaAddOn.h>
// Support Kit
#include <Debug.h>

// Debugging Macros
#define D_UTILITY(x) //PRINT(x)

// -------------------------------------------------------- //
// Utility functions
// -------------------------------------------------------- //

bool
VSTUtils::isVSTPlugin(
	const char *path) {
	D_UTILITY(("VSTUtils::isVSTPlugin(%s)\n", path));

	// load plugin image
	image_id image = load_add_on(path);
	if (!image) {
		D_UTILITY((" -> file %s not found\n", path));
		return false;
	}

	// find instantiation function
	AEffect *(*main_plugin)(audioMasterCallback);
	status_t error = get_image_symbol(image, "main_plugin", B_SYMBOL_TYPE_DATA,
									  reinterpret_cast<void **>(&main_plugin));
	unload_add_on(image);

	if (error) {
		D_UTILITY((" -> symbol 'main_plugin' not found\n"));
		return false;
	}

	return true;
}

status_t
VSTUtils::loadVSTPlugin(
	vst_plugin_ref *ref,
	AEffect **outEffect) {
	D_UTILITY(("VSTUtils::loadVSTPlugin('%s')\n", ref->path.Leaf()));

	status_t error = B_ERROR;
	AEffect *(*main_plugin)(audioMasterCallback);

	// check if the plugin is still loaded
	image_info info;
	if (ref->image > 0) {
		error = get_image_info(ref->image, &info);
	}
	if (error) {
		// load the image
		ref->image = load_add_on(ref->path.Path());
		if (ref->image == 0) {
			// loading failed
			return B_FILE_NOT_FOUND;
		}
	}

	// get the instantiation function
	error = get_image_symbol(ref->image, "main_plugin",
							 B_SYMBOL_TYPE_DATA,
							 reinterpret_cast<void **>(&main_plugin));
	if (error) {
		// not a plugin
		status_t unloadErr = unload_add_on(ref->image);
		if (unloadErr) {
			D_UTILITY(("### COULD NOT UNLOAD ADD-ON!(%s)\n", strerror(unloadErr)));
		}
		return error;
	}

	// instantiate
	*outEffect = (*main_plugin)(AudioMaster::callback);
	if (!(*outEffect)) {
		D_UTILITY((" -> instantiation call failed\n"));
		status_t unloadErr = unload_add_on(ref->image);
		if (unloadErr) {
			D_UTILITY(("### COULD NOT UNLOAD ADD-ON!(%s)\n", strerror(unloadErr)));
		}
		return B_ERROR;
	}

	return B_OK;
}

char *
VSTUtils::makeNameFor(
	const char *path,
	AEffect *effect) {
	D_UTILITY(("VSTUtils::makeNameFor(%s)\n", path));

	// acquire the plugins name
	char *name = new char[B_MEDIA_NAME_LENGTH];
	if (!effect->dispatcher(effect, effGetEffectName, 0, 0,
							reinterpret_cast<void *>(name), 0.0)) {
		BPath p(path);
		status_t error = p.InitCheck();
		if (error) {
			D_UTILITY((" -> path not valid (%s)\n", strerror(error)));
			return 0;
		}
		strncpy(name, p.Leaf(), B_MEDIA_NAME_LENGTH);
	}
	return name;
}

status_t
VSTUtils::makeFlavorFor(
	const char *path,
	int32 internalID,
	AEffect *effect,
	flavor_info **outInfo) {
	D_UTILITY(("VSTUtils::makeFlavorFor()\n"));

	if (!effect) {
		return B_ERROR;
	}

	// open the plug
	effect->dispatcher(effect, effOpen, 0, 0, 0, 0.0);

	// build flavor_info
	flavor_info *info = new flavor_info;
	info->name = makeNameFor(path, effect);
	info->internal_id = internalID;
	info->flavor_flags = 0;
	info->possible_count = 0;
	info->kinds = B_CONTROLLABLE;
	if (effect->numInputs > 0) {
		info->kinds |= B_BUFFER_CONSUMER;
	}
	if (effect->numOutputs > 0) {
		info->kinds |= B_BUFFER_PRODUCER;
	}

	// and some more information
	info->info = new char[VSTDefs::VST_VENDOR_STRING_LENGTH
						  + VSTDefs::VST_PRODUCT_STRING_LENGTH + 1];
	char vendor[VSTDefs::VST_VENDOR_STRING_LENGTH];
	char product[VSTDefs::VST_PRODUCT_STRING_LENGTH];
	if (effect->dispatcher(effect, effGetVendorString, 0, 0, vendor, 0.0)
	 && effect->dispatcher(effect, effGetProductString, 0, 0, product, 0.0)) {
		sprintf(info->info, "%s\n%s", product, vendor);
	}
	else {
		int32 version = effect->dispatcher(effect, effGetVstVersion, 0, 0, 0, 0.0);
		if (version < 2) {
			version = 1;
		}
		sprintf(info->info, "Plugin for VST %.1f", static_cast<float>(version));
	}

	// store input information
	if (effect->numInputs == 1) {
		// only mono in
		info->in_format_count = 1;
		media_format *inFormats = new media_format[1];
		inFormats[0].type = B_MEDIA_RAW_AUDIO;
		inFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
		inFormats[0].u.raw_audio.channel_count = 1;
		info->in_formats = inFormats;
	}
	else {
		if (!(effect->numInputs % 2)
		 && !(effect->flags & effFlagsCanMono)) {
			// only stereo in
			info->in_format_count = 1;
			media_format *inFormats = new media_format[1];
			inFormats[0].type = B_MEDIA_RAW_AUDIO;
			inFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
			inFormats[0].u.raw_audio.channel_count = 2;
			info->in_formats = inFormats;
		}
		else {
			// stereo & mono in
			info->in_format_count = 2;
			media_format *inFormats = new media_format[2];
			inFormats[0].type = B_MEDIA_RAW_AUDIO;
			inFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
			inFormats[0].u.raw_audio.channel_count = 1;
			inFormats[1].type = B_MEDIA_RAW_AUDIO;
			inFormats[1].u.raw_audio = media_raw_audio_format::wildcard;
			inFormats[1].u.raw_audio.channel_count = 2;
			info->in_formats = inFormats;
		}
	}

	// store output information
	if (effect->numOutputs == 1) {
		// only mono out
		info->out_format_count = 1;
		media_format *outFormats = new media_format[1];
		outFormats[0].type = B_MEDIA_RAW_AUDIO;
		outFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
		outFormats[0].u.raw_audio.channel_count = 1;
		info->out_formats = outFormats;
	}
	else {
		if (!(effect->numOutputs % 2)) {
			// stereo out
			info->out_format_count = 1;
			media_format *outFormats = new media_format[1];
			outFormats[0].type = B_MEDIA_RAW_AUDIO;
			outFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
			outFormats[0].u.raw_audio.channel_count = 2;
			info->out_formats = outFormats;
		}
		else {
			// stereo & mono out
			info->out_format_count = 2;
			media_format *outFormats = new media_format[2];
			outFormats[0].type = B_MEDIA_RAW_AUDIO;
			outFormats[0].u.raw_audio = media_raw_audio_format::wildcard;
			outFormats[0].u.raw_audio.channel_count = 1;
			outFormats[1].type = B_MEDIA_RAW_AUDIO;
			outFormats[1].u.raw_audio = media_raw_audio_format::wildcard;
			outFormats[1].u.raw_audio.channel_count = 2;
			info->out_formats = outFormats;
		}
	}

	*outInfo = info;
	return B_OK;
}

bool
VSTUtils::isSupported(
	AEffect *effect,
	char **outFailureText) {
	D_UTILITY(("VSTUtils::isSupported()\n"));

	return true;
}

// END - VSTUtils.cpp
