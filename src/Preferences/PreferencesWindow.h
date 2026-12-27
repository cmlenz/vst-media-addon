// PreferencesWindow.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		30jan2000		Begun
//

#ifndef __PreferencesWindow_H__
#define __PreferencesWindow_H__

// Interface Kit
#include <Window.h>

class PreferencesWindow
	: public BWindow {

public:						// Ctor/Dtor

							PreferencesWindow(
								BRect frame);

	virtual					~PreferencesWindow();

public:						// BWindow implementation

	virtual void			MessageReceived(
								BMessage *message);

	virtual bool			QuitRequested();

private:					// Internal Constants

	static const BRect		PREFERENCES_RECT;
};

#endif /* __PreferencesWindow_H__ */
