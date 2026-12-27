// PreferencesApp.h
//
// * PURPOSE
//
// * HISTORY
//   c.lenz		5mar00		Begun
//

#ifndef __PreferencesApp_H__
#define __PreferencesApp_H__

// Application Kit
#include <Application.h>

class BWindow;

class PreferencesApp
	: public BApplication {

public:						// Ctor/Dtor

							PreferencesApp();

public:						// BWindow implementation

	virtual void			AboutRequested();

	virtual void			MessageReceived(
								BMessage *message);

	virtual bool			QuitRequested();

private:					// Data Members

	BWindow				   *m_preferencesWindow;

	BWindow				   *m_aboutWindow;
};

#endif /* __PreferencesApp_H__ */
