// PreferencesApp.cpp

#include "PreferencesApp.h"
#include "Preferences.h"
#include "PreferencesWindow.h"
#include "AboutView.h"

// Application Kit
#include <Application.h>
#include <Message.h>
#include <Messenger.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// main() function
// -------------------------------------------------------- //

int main() {

	PreferencesApp app;
	return app.Run();
}

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

PreferencesApp::PreferencesApp()
	: BApplication("application/x-vnd.cell.VSTMediaAddOn"),
	  m_preferencesWindow(0),
	  m_aboutWindow(0) {
	D_ALLOC(("PreferencesApp::PreferencesApp()\n"));

	// acquire the window frame rect from prefs
	Preferences *prefs = Preferences::getInstance();
	BRect r = prefs->getFrame();

	m_preferencesWindow = new PreferencesWindow(r);
	m_preferencesWindow->Show();
}

// -------------------------------------------------------- //
// BApplication implementation
// -------------------------------------------------------- //

void PreferencesApp::AboutRequested() {
	D_HOOK(("PreferencesApp::AboutRequested()\n"));

	if (!m_aboutWindow) {
		AboutView *view = new AboutView();
		BRect r = view->Bounds();
		r.OffsetTo(m_preferencesWindow->Frame().LeftTop());
		r.OffsetBy(100.0, 100.0);
		m_aboutWindow = new BWindow(r, "About vst.media_addon",
									B_TITLED_WINDOW,
									B_NOT_ZOOMABLE | B_NOT_RESIZABLE);
		m_aboutWindow->AddChild(view);
		m_aboutWindow->Show();
	}
	else {
		m_aboutWindow->Activate();
	}
}

void PreferencesApp::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("PreferencesApp::MessageReceived()\n"));

	switch (message->what) {
		case AboutView::WINDOW_CLOSED: {
			m_aboutWindow = 0;
			break;
		}
		default: {
			BApplication::MessageReceived(message);
		}
	}
}

bool PreferencesApp::QuitRequested() {
	D_HOOK(("PreferencesApp::QuitRequested()\n"));

	if (m_aboutWindow) {
		m_aboutWindow->Lock();
		m_aboutWindow->Quit();
	}

	return true;
}

// END -- PreferencesWindow.cpp --
