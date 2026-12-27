// PreferencesWindow.cpp

#include "PreferencesWindow.h"
#include "Preferences.h"
#include "PreferencesView.h"

// Application Kit
#include <Application.h>
#include <Message.h>
#include <Messenger.h>
// Interface Kit
#include <InterfaceDefs.h>
#include <TabView.h>
#include <View.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

PreferencesWindow::PreferencesWindow(
	BRect frame)
	: BWindow(frame, "VST",
			  B_TITLED_WINDOW,
			  B_NOT_RESIZABLE | B_NOT_ZOOMABLE | B_ASYNCHRONOUS_CONTROLS) {
	D_ALLOC(("PreferencesWindow::PreferencesWindow()\n"));

	// add the view
	PreferencesView *view;
	AddChild(view = new PreferencesView(Bounds()));
	float width, height;
	view->GetPreferredSize(&width, &height);
	ResizeTo(width, height);
}

PreferencesWindow::~PreferencesWindow() {
	D_ALLOC(("PreferencesWindow::~PreferencesWindow()\n"));

}

// -------------------------------------------------------- //
// BWindow implementation
// -------------------------------------------------------- //

void
PreferencesWindow::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("PreferencesWindow::MessageReceived()\n"));

	switch (message->what) {
		default: {
			BWindow::MessageReceived(message);
		}
	}
}

bool
PreferencesWindow::QuitRequested() {
	D_HOOK(("PreferencesWindow::QuitRequested()\n"));

	// Save the current window frame to prefs
	Preferences *prefs = Preferences::getInstance();
	prefs->setFrame(Frame());

	// Notify the application
	BMessenger(be_app).SendMessage(B_QUIT_REQUESTED);
	return true;
}

// -------------------------------------------------------- //
// Internal Constants
// -------------------------------------------------------- //

const BRect
PreferencesWindow::PREFERENCES_RECT =
	BRect(0.0, 0.0, 400.0, 300.0);

// END -- PreferencesWindow.cpp --
