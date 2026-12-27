// Preferences.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		11feb2000	Begun
//

#ifndef __Preferences_H__
#define __Preferences_H__

// Application Kit
#include <Message.h>
// Storage Kit
#include <Path.h>

class Preferences {

protected:					// Constructor/Destructor

							Preferences();

	virtual					~Preferences();

public:						// Singleton Access

	static Preferences	   *getInstance();

public:						// Operations

	void					setDefaults();

	void					update();

public:						// Global Settings

	void					getPath(
								char path[]);

	void					setPath(
								const char path[]);

	BRect					getFrame();

	void					setFrame(
								BRect rect);

public:						// Plugin Settings

	void					setPluginInfo(
								BString name,
								const flavor_info *info);

	bool					getPluginInfo(
								BString name,
								flavor_info **outInfo);

	void					setPluginSettings(
								BString name,
								BMessage *message);

	BMessage *				getPluginSettings(
								BString name);

	void					removePluginSettings(
								BString name);

	void					removeAllPluginSettings();

protected:					// Internal Operations

	status_t				readSettingsFile(
								BMessage *message);

	void					writeSettingsFile(
								BMessage *message);

private:					// Data Members

	BPath					m_settingsPath;

	BMessage *				m_settings;

	status_t				m_init;

private:					// Static Data

	static Preferences	   *s_instance;
};

#endif /* __ConfigApp_H__ */
