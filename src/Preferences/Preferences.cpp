// Preferences.cpp

#include "Preferences.h"
#include "VSTDefs.h"

// Application Kit
#include <Message.h>
// Media Kit
#include <MediaAddOn.h>
// Storage Kit
#include <Directory.h>
#include <Entry.h>
#include <File.h>
#include <FindDirectory.h>
#include <Errors.h>
// Support Kit
#include <Debug.h>
#include <String.h>
// Posix
#include <string.h>

// Debugging Macros
#define D_ALLOC(x) //PRINT(x)			// Constructor/Destructor
#define D_OPERATION(x) //PRINT(x)		// Operations
#define D_GLOBAL(x) //PRINT(x)			// Global Settings
#define D_PLUGIN(x) //PRINT(x)			// Plugin Settings
#define D_INTERNAL(x) //PRINT(x)		// Internal Operations

// -------------------------------------------------------- //
// Static Data Init
// -------------------------------------------------------- //

Preferences *Preferences::s_instance = 0;

// -------------------------------------------------------- //
// Internal Constants
// -------------------------------------------------------- //

const uint32
VST_GLOBAL_SETTINGS = 'vstP';

const uint32
VST_PLUGIN_SETTINGS = 'vstS';

const char *
VST_DEFAULT_PATH = "/boot/home/config/add-ons/media/vstplugins";

const BRect
VST_DEFAULT_PREFS_FRAME(100.0, 100.0, 500.0, 400.0);

const uint32
VST_ADDON_PREFS_VERSION = 40;

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

Preferences::Preferences() {
	D_ALLOC(("Preferences::Preferences()\n"));

	m_init = find_directory(B_USER_SETTINGS_DIRECTORY, &m_settingsPath);
	if (m_init != B_OK) {
		D_ALLOC((" -> Could not find 'settings' directory !\n"));
		return;
	}

	BDirectory dir(m_settingsPath.Path());
	m_init = dir.InitCheck();
	if (m_init != B_OK) {
		D_ALLOC((" -> Path '%s' is not a valid directory !\n", m_settingsPath.Path()));
		return;
	}

	BEntry entry;
	if ((dir.FindEntry("Media", &entry) != B_OK)
	 || (dir.SetTo(&entry) != B_OK)) {
		m_init = dir.CreateDirectory("Media", &dir);
		if (m_init != B_OK) {
			D_ALLOC((" -> Could not create 'Media' directory !\n"));
			return;
		}
	}

	if ((dir.FindEntry("vst", &entry) != B_OK)
	 || (dir.SetTo(&entry) != B_OK)) {
		m_init = dir.CreateDirectory("vst", &dir);
		if (m_init != B_OK) {
			D_ALLOC((" -> Could not create 'vst' directory !\n"));
			return;
		}
	}

	BFile file;
	if ((dir.FindEntry("settings", &entry) != B_OK)
	 || (file.SetTo(&entry, B_READ_ONLY))) {
		m_init = dir.CreateFile("settings", &file);
		if (m_init != B_OK) {
			D_ALLOC((" -> Could not create 'settings' file\n"));
			return;
		}
		dir.FindEntry("settings", &entry);
	}

	if (entry.GetPath(&m_settingsPath) != B_OK) {
		m_settingsPath.Unset();
	}

	m_init = file.InitCheck();
	if (m_init != B_OK) {
		D_ALLOC((" -> Somethings wrong with the file: '%s'\n", strerror(m_init)));
		return;
	}

	m_settings = new BMessage(VST_GLOBAL_SETTINGS);
	m_init = m_settings->Unflatten(&file);
	if (m_init != B_OK) {
		D_ALLOC((" -> Could not unflatten message !\n"));
	}

	update();
}

Preferences::~Preferences() {
	D_ALLOC(("Preferences::~Preferences()\n"));

}

// -------------------------------------------------------- //
// Singleton Access
// -------------------------------------------------------- //

Preferences *
Preferences::getInstance() {
	D_ALLOC(("Preferences::getInstance()\n"));

	if (!s_instance) {
		s_instance = new Preferences();
	}
	return s_instance;
}

// -------------------------------------------------------- //
// Operations
// -------------------------------------------------------- //

void
Preferences::setDefaults() {
	D_OPERATION(("Preferences::setDefaults()\n"));

	BPath path;
	if (find_directory(B_USER_ADDONS_DIRECTORY, &path) != B_OK) {
		D_OPERATION((" -> Could not find 'add-ons' directory !\n"));
		return;
	}
	path.Append("media/vstplugins");
	setPath(path.Path());
}

void
Preferences::update() {

	int32 version = 0;
	m_settings->FindInt32("preferences:version", &version);
	if (version < 40) {
		BString pluginsDirectory;
		if (m_settings->FindString("plugins directory", &pluginsDirectory) == B_OK) {
			m_settings->RemoveName("plugins directory");
			m_settings->AddString("Plugin Directory", pluginsDirectory);
		}
		BRect windowFrame;
		if (m_settings->FindRect("window frame", &windowFrame) == B_OK) {
			m_settings->RemoveName("window frame");
			m_settings->AddRect("preferences:frame", windowFrame);
		}
		m_settings->AddInt32("preferences:version", VST_ADDON_PREFS_VERSION);
		writeSettingsFile(m_settings);
	}
}

// -------------------------------------------------------- //
// Global Settings
// -------------------------------------------------------- //

void
Preferences::getPath(
	char path[]) {
	D_GLOBAL(("Preferences::getPath()\n"));

	BString s;
	if (m_settings->FindString("Plugin Directory", &s) != B_OK) {
		s = VST_DEFAULT_PATH;
		m_settings->AddString("Plugin Directory", s);
		writeSettingsFile(m_settings);
	}
	s.CopyInto(path, 0, B_PATH_NAME_LENGTH);
}

void
Preferences::setPath(
	const char path[]) {
	D_GLOBAL(("Preferences::setPath(%s)\n", path));

	if (m_settings->ReplaceString("Plugin Directory", path) != B_OK) {
		m_settings->AddString("Plugin Directory", path);
	}
	writeSettingsFile(m_settings);
}

BRect
Preferences::getFrame() {
	D_GLOBAL(("Preferences::getFrame()\n"));

	BRect frame;
	if (m_settings->FindRect("preferences:frame", &frame) != B_OK) {
		frame = VST_DEFAULT_PREFS_FRAME;
		m_settings->AddRect("preferences:frame", frame);
		writeSettingsFile(m_settings);
	}
	return frame;
}

void
Preferences::setFrame(
	BRect rect) {
	D_GLOBAL(("Preferences::setFrame()\n"));

	if (m_settings->ReplaceRect("preferences:frame", rect) != B_OK) {
		m_settings->AddRect("preferences:frame", rect);
	}
	writeSettingsFile(m_settings);
}

// -------------------------------------------------------- //
// Plugin Settings
// -------------------------------------------------------- //

void
Preferences::setPluginInfo(
	BString name,
	const flavor_info *info) {
	D_PLUGIN(("Preferences::addPlugin(%s)\n", name.String()));

	if (!info) {
		return;
	}

	// build flavor info message
	BMessage plugMsg(VST_PLUGIN_SETTINGS);
	plugMsg.AddString("name", info->name);
	plugMsg.AddString("info", info->info);
	plugMsg.AddInt64("kinds", (int64)info->kinds);
	plugMsg.AddInt32("in_format_count", info->in_format_count);
	for (int32 i = 0; i < info->in_format_count; i++) {
		plugMsg.AddInt32("in_format:type",
						 (int32)info->in_formats[i].type);
		if (info->in_formats[i].type == B_MEDIA_RAW_AUDIO) {
			plugMsg.AddInt32("in_format:channel_count",
							 (int32)info->in_formats[i].u.raw_audio.channel_count);
		}
	}
	plugMsg.AddInt32("out_format_count", info->out_format_count);
	for (int32 i = 0; i < info->out_format_count; i++) {
		plugMsg.AddInt32("out_format:type",
						 (int32)info->out_formats[i].type);
		if (info->out_formats[i].type == B_MEDIA_RAW_AUDIO) {
			plugMsg.AddInt32("out_format:channel_count",
							 (int32)info->out_formats[i].u.raw_audio.channel_count);
		}
	}

	// update settings file
	name.Prepend("plugin:");
	if (m_settings->ReplaceMessage(name.String(), &plugMsg) != B_OK) {
		m_settings->AddMessage(name.String(), &plugMsg);
	}
	writeSettingsFile(m_settings);
}

bool
Preferences::getPluginInfo(
	BString name,
	flavor_info **outInfo) {
	D_PLUGIN(("Preferences::findPluginInfo(%s)\n", name.String()));

	if (!outInfo) {
		return false;
	}

	name.Prepend("plugin:");
	BMessage plugMsg;
	if (m_settings->FindMessage(name.String(), &plugMsg) != B_OK) {
		return false;
	}

	flavor_info *info = new flavor_info;
	BString str;
	plugMsg.FindString("name", &str);
	info->name = new char[str.Length() + 1];
	str.CopyInto(info->name, 0, str.Length());
	info->name[str.Length()] = 0;
	plugMsg.FindString("info", &str);
	info->info = new char[str.Length() + 1];
	str.CopyInto(info->info, 0, str.Length());
	info->info[str.Length()] = 0;
	plugMsg.FindInt64("kinds", (int64 *)&info->kinds);
	info->flavor_flags = 0;
	info->possible_count = 0;
	plugMsg.FindInt32("in_format_count", &info->in_format_count);
	info->in_format_flags = 0;
	media_format *inFormats = new media_format[info->in_format_count];
	for (int32 i = 0; i < info->in_format_count; i++) {
		// retrieve in formats
		plugMsg.FindInt32("in_format:type", (int32 *)&inFormats[i].type);
		if (inFormats[i].type == B_MEDIA_RAW_AUDIO) {
			inFormats[i].u.raw_audio = media_raw_audio_format::wildcard;
			plugMsg.FindInt32("in_format:channel_count", i,
							  (int32 *)&inFormats[i].u.raw_audio.channel_count);
		}
	}
	info->in_formats = inFormats;
	plugMsg.FindInt32("out_format_count", &info->out_format_count);
	info->out_format_flags = 0;
	media_format *outFormats = new media_format[info->out_format_count];
	for (int32 i = 0; i < info->out_format_count; i++) {
		// retrieve out formats
		plugMsg.FindInt32("out_format:type", (int32 *)&outFormats[i].type);
		if (outFormats[i].type == B_MEDIA_RAW_AUDIO) {
			outFormats[i].u.raw_audio = media_raw_audio_format::wildcard;
			plugMsg.FindInt32("out_format:channel_count", i,
							  (int32 *)&outFormats[i].u.raw_audio.channel_count);
		}
	}
	info->out_formats = outFormats;
	*outInfo = info;

	return true;
}

BMessage *
Preferences::getPluginSettings(
	BString name) {
	D_PLUGIN(("Preferences::getPluginSettings(%s)\n", name.String()));

	name.Prepend("plugin:");
	BMessage *plugMsg = new BMessage();
	if (m_settings->FindMessage(name.String(), plugMsg) == B_OK) {
		return plugMsg;
	}

	return NULL;
}

void
Preferences::setPluginSettings(
	BString name,
	BMessage *settings) {
	D_PLUGIN(("Preferences::setPluginSettings(%s)\n", name.String()));

	name.Prepend("plugin:");
	if (m_settings->ReplaceMessage(name.String(), settings) != B_OK) {
		m_settings->AddMessage(name.String(), settings);
	}
	writeSettingsFile(m_settings);
}

void
Preferences::removePluginSettings(
	BString name) {
	D_PLUGIN(("Preferences::removePluginSettings(%s)\n", name.String()));

	name.Prepend("plugin:");
	if (m_settings->RemoveName(name.String()) == B_OK) {
		writeSettingsFile(m_settings);
	}
}

void
Preferences::removeAllPluginSettings() {
	D_PLUGIN(("Preferences::removeAllPluginSettings()\n"));

	char **name;
	type_code type;
	int32 count;

	while (m_settings->GetInfo(B_MESSAGE_TYPE, 0, name, &type, &count) == B_OK) {
		D_PLUGIN((" -> removing name %s ...\n", name[0]));
		m_settings->RemoveName(name[0]);
	}

	writeSettingsFile(m_settings);
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

status_t
Preferences::readSettingsFile(
	BMessage *message) {
	D_INTERNAL(("Preferences::readSettingsFile()\n"));

	status_t error;

	// read settings file
	BFile file(m_settingsPath.Path(), B_READ_ONLY);
	error = file.InitCheck();
	if (error) {
		D_INTERNAL((" -> could not save frame: settings file not valid !\n"));
		return error;
	}
	error = message->Unflatten(&file);
	if (error) {
		D_INTERNAL((" -> could not unflatten file !\n"));
		return error;
	}

	return B_OK;
}

void
Preferences::writeSettingsFile(
	BMessage *message) {
	D_INTERNAL(("Preferences::writeSettingsFile()\n"));

	// write settings file
	BFile file(m_settingsPath.Path(), B_WRITE_ONLY);
	if (file.InitCheck() != B_OK) {
		D_INTERNAL((" -> could not save frame: settings file not valid !\n"));
		return;
	}
	if (message->Flatten(&file) != B_OK) {
		D_INTERNAL((" -> could not save frame: Flatten() failed !\n"));
		return;
	}
}

// END -- Preferences.cpp --
