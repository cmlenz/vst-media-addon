// VSTEditorWindow.cpp

#include "VSTEditorWindow.h"
#include "VSTEditorView.h"
#include "VSTDefs.h"
#include "VSTPlugin.h"
#include "AudioMaster.h"
#include "aeffectx.h"

// Application Kit
#include <MessageRunner.h>
// Interface Kit
#include <Screen.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)
#define D_MESSAGE(x) //PRINT(x)

// -------------------------------------------------------- //
// Static Member Initialization
// -------------------------------------------------------- //

const BRect VSTEditorWindow::VST_INIT_RECT(25.0, 25.0, 225.0, 225.0);

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

VSTEditorWindow::VSTEditorWindow(
	const char *title,
	AEffect *effect,
	VSTPlugin *plugIn)
	: BWindow(BRect(-300.0, -300.0, -200.0, -200.0),
			  title, B_TITLED_WINDOW,
			  B_NOT_RESIZABLE | B_WILL_ACCEPT_FIRST_CLICK |
			  B_ASYNCHRONOUS_CONTROLS),
	  m_plugIn(plugIn),
	  m_effect(effect),
	  m_view(0),
	  m_messageRunner(0) {
	D_ALLOC(("VSTEditorWindow::VSTEditorWindow()\n"));

	Show();
}

VSTEditorWindow::~VSTEditorWindow() {
	D_ALLOC(("VSTEditorWindow::~VSTEditorWindow()\n"));

	m_effect->dispatcher(m_effect, effEditClose,
					     0, 0, 0, 0.0);

	if (m_messageRunner) {
		delete m_messageRunner;
		m_messageRunner = 0;
	}
}

// -------------------------------------------------------- //
// BWindow Implementation
// -------------------------------------------------------- //

void
VSTEditorWindow::Hide() {
	D_HOOK(("VSTEditorWindow::Hide()\n"));

	if (m_effect->flags & effFlagsHasEditor) {
		m_effect->dispatcher(m_effect, effEditSleep, 0, 0, 0, 0.0);
	}

	BWindow::Hide();
}

void
VSTEditorWindow::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("VSTEditorWindow::MessageReceived()\n"));

	switch (message->what) {
		case VSTDefs::VST_START_EDITOR: {
			D_MESSAGE((" -> VSTDefs::VST_START_EDITOR\n"));
			_startEditor();
			break;
		}
		case VSTDefs::VST_IDLE_EDITOR: {
			D_MESSAGE((" -> VSTDefs::VST_IDLE_EDITOR\n"));
			if (m_effect->flags & effFlagsHasEditor) {
				m_effect->dispatcher(m_effect, effEditIdle, 0, 0, 0, 0.0);
			}
			break;
		}
		case VSTDefs::VST_UPDATE_DISPLAY:
		case VSTDefs::VST_UPDATE_VU:
		case VSTDefs::VST_SET_VU_RATE: {
			D_MESSAGE((" -> VSTDefs::VST_UPDATE_DISPLAY/VST_UPDATE_VU/VST_SET_VU_RATE\n"));
			if (!(m_effect->flags & effFlagsHasEditor)) {
				D_MESSAGE((" -> pass on to editor view\n"));
				m_view->MessageReceived(message);
			}
			break;
		}
		default: {
			BWindow::MessageReceived(message);
		}
	}
}

void
VSTEditorWindow::Minimize(
	bool minimize) {
	D_HOOK(("VSTEditorWindow::Minimize()\n"));

	if (m_effect->flags & effFlagsHasEditor) {
		if (minimize) {
			m_effect->dispatcher(m_effect, effEditSleep, 0, 0, 0, 0.0);
		}
		else {
			m_effect->dispatcher(m_effect, effEditTop, 0, 0, 0, 0.0);
		}
	}
	BWindow::Minimize(minimize);
}

void
VSTEditorWindow::Quit() {
	D_HOOK(("VSTEditorWindow::Quit()\n"));

	// save window rect in settings
	BMessage *settings = m_plugIn->loadSettings();
	if (settings->ReplaceRect("editor:frame", Frame()) != B_OK) {
		settings->AddRect("editor:frame", Frame());
	}
	m_plugIn->saveSettings(settings);

	BWindow::Quit();
}

bool
VSTEditorWindow::QuitRequested() {
	D_HOOK(("VSTEditorWindow::QuitRequested()\n"));

	// tell the node
	port_id port = AudioMaster::getPortFor(m_effect);
	if (write_port_etc(port, VSTDefs::VST_EDITOR_CLOSED, 0, 0,
					   B_TIMEOUT, 10000) != B_OK) {
		D_ALLOC((" -> failed to notify node !\n"));
	}

	return true;
}

void
VSTEditorWindow::Show() {
	D_HOOK(("VSTEditorWindow::Show()\n"));

	if (m_effect->flags & effFlagsHasEditor) {
		m_effect->dispatcher(m_effect, effEditTop, 0, 0, 0, 0.0);
	}
	BWindow::Show();
}

void
VSTEditorWindow::Zoom(
	BPoint origin,
	float width,
	float height) {
	D_HOOK(("VSTEditorWindow::Zoom()\n"));

	if (Bounds() == VSTEditorView::NormalBounds()) {
		ResizeTo(VSTEditorView::ExpandedBounds().Width(),
				 VSTEditorView::ExpandedBounds().Height());
	}
	else {
		ResizeTo(VSTEditorView::NormalBounds().Width(),
				 VSTEditorView::NormalBounds().Height());
	}
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

void
VSTEditorWindow::_startEditor() {
	D_INTERNAL(("VSTEditorWindow::_startEditor()\n"));

	BRect frame;

	if (m_effect->flags & effFlagsHasEditor) {
		D_INTERNAL((" -> plug has editor\n"));

		// acquire frame rect
		short *rect = 0;
		m_effect->dispatcher(m_effect, effEditGetRect, 0, 0, &rect, 0.0);
		if (rect == 0) {
			D_INTERNAL((" -> could not acquire rect !\n"));
		}

		// create target view
		frame.Set(0.0, 0.0, rect[3] - 1, rect[2] - 1);
		m_view = new BView(frame, 0, B_FOLLOW_NONE, 0);
		AddChild(m_view);
		m_view->SetViewColor(B_TRANSPARENT_COLOR);

		// open editor
		m_effect->dispatcher(m_effect, effEditOpen, 0, 0, m_view, 0.0);
		m_effect->dispatcher(m_effect, effEditTop, 0, 0, 0, 0.0);
		SetFlags(Flags() | B_NOT_ZOOMABLE);

		// register for idle calls
		m_messageRunner = new BMessageRunner(BMessenger(0, this),
											 new BMessage(VSTDefs::VST_IDLE_EDITOR),
											 100 * 1000); // 100 ms
		if (m_messageRunner->InitCheck() != B_OK) {
			D_INTERNAL((" -> failed to create BMessageRunner for idle calls !\n"));
			delete m_messageRunner;
			m_messageRunner = 0;
		}
	}
	else {
		D_INTERNAL((" -> plug doesn't have editor\n"));
		m_view = new VSTEditorView(Bounds(), m_plugIn, m_effect);
		AddChild(m_view);
		frame = VSTEditorView::NormalBounds();
	}

	// position window at screen center or at position saved in settings;
	// constrain to screen
	BScreen screen;
	BRect screenRect = screen.Frame();
	BMessage *settings = m_plugIn->loadSettings();
	BRect settingsRect;
	if (settings && (settings->FindRect("editor:frame", &settingsRect) == B_OK)
	 && (screenRect.Intersects(settingsRect))) {
		MoveTo(settingsRect.LeftTop());
	}
	else {
		MoveTo(screenRect.Width() / 2.0 - frame.Width() / 2.0,
			   screenRect.Height() / 2.0 - frame.Height() / 2.0);
	}
	ResizeTo(frame.Width(), frame.Height());
	if (settings) {
		delete settings;
	}
}

// END -- VSTEditorWindow.cpp --
