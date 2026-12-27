// VSTParameterView.cpp

#include "VSTParameterView.h"
#include "VSTParameterItem.h"
#include "VSTPlugin.h"

// Application Kit
#include <Messenger.h>
// Interface Kit
#include <InterfaceDefs.h>
#include <ScrollBar.h>
#include <Window.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)
#define D_MOUSE(x) //PRINT (x)

// -------------------------------------------------------- //
// Static Data Initialization
// -------------------------------------------------------- //

float VSTParameterView::s_keyStepSize = 0.01;

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

VSTParameterView::VSTParameterView(
	BRect frame,
	VSTPlugin *plugIn)
	: BListView(frame, "ParameterView", B_SINGLE_SELECTION_LIST,
				B_FOLLOW_ALL_SIDES),
	  m_plugIn(plugIn),
	  m_draggingParameter(false),
	  m_draggingList(false) {
	D_ALLOC(("VSTParameterView::VSTParameterView()\n"));

	SetViewColor(0, 0, 0, 255);
}

VSTParameterView::~VSTParameterView() {
	D_ALLOC(("VSTParameterView::~VSTParameterView()\n"));

}

// -------------------------------------------------------- //
// BView Implementation
// -------------------------------------------------------- //

void VSTParameterView::AttachedToWindow() {
	D_HOOK(("VSTParameterView::AttachedToWindow()\n"));

	for (int32 i = 0; i < m_plugIn->countParameters(); i++) {
		char name[32];
		char label[32];
		char display[32];
		m_plugIn->getParameterInfo(i, name, label, display);
		AddItem(new VSTParameterItem(i, name, label, display));
	}

	BScrollBar *scrollBar = ScrollBar(B_VERTICAL);
	BListItem *item = FirstItem();
	if (item) {
		float step = item->Height() + 2.0;
		scrollBar->SetSteps(floor(step), floor(Bounds().Height()));
	}
	else {
		// no parameters defined
		scrollBar->SetRange(0.0, 0.0);
	}

	MakeFocus(true);
}

void VSTParameterView::KeyDown(
	const char *bytes,
	int32 numBytes) {
	D_HOOK(("VSTParameterView::KeyDown()\n"));

	switch (bytes[0]) {
		case B_LEFT_ARROW: {
			if (CurrentSelection() >= 0) {
				BMessage message(PARAMETER_CHANGED);
				message.AddInt32("parameterID", CurrentSelection());
				message.AddFloat("step", 0.0f - s_keyStepSize);
				BMessenger messenger(Parent(), Window());
				messenger.SendMessage(&message, this);
			}
			break;
		}
		case B_RIGHT_ARROW: {
			if (CurrentSelection() >= 0) {
				BMessage message(PARAMETER_CHANGED);
				message.AddInt32("parameterID", CurrentSelection());
				message.AddFloat("step", s_keyStepSize);
				BMessenger messenger(Parent(), Window());
				messenger.SendMessage(&message, this);
			}
			break;
		}
		default: {
			BListView::KeyDown(bytes, numBytes);
		}
	}
}

void VSTParameterView::MakeFocus(
	bool focused) {
	D_HOOK(("VSTParameterView::MakeFocus()\n"));

	// don't let BListView draw the highlighted border !
	BView::MakeFocus();
}

void VSTParameterView::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("VSTParameterView::MessageReceived()\n"));

	switch (message->what) {
		case PARAMETER_CHANGED: {
			D_MESSAGE((" -> PARAMETER_CHANGED\n"));
			// blindly look for changes in the display string of _every_
			// parameter
			for (int32 i = 0; i < m_plugIn->countParameters(); i++) {
				char display[32];
				m_plugIn->getParameterInfo(i, 0, 0, display);
				VSTParameterItem *item = dynamic_cast<VSTParameterItem *>(ItemAt(i));
				if (item) {
					item->updateParameterDisplay(this, display);
				}
			}
			break;
		}
		default: {
			BListView::MessageReceived(message);
		}
	}
}

void VSTParameterView::MouseDown(
	BPoint point) {
	D_MOUSE(("VSTParameterView::MouseDown()\n"));

	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS | B_NO_POINTER_HISTORY);

	m_lastDragPoint = ConvertToScreen(point);
	int32 buttons;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);

	if (buttons == B_TERTIARY_MOUSE_BUTTON) {
		m_draggingList = true;
	}
	else {
		int32 index = IndexOf(point);
		if (index < 0) {
			DeselectAll();
			return;
		}
		Select(index);
		m_draggingParameter = true;
		m_fineGrained = (buttons == B_SECONDARY_MOUSE_BUTTON)
						|| (modifiers() & B_CONTROL_KEY);
	}
}

void VSTParameterView::MouseMoved(
	BPoint point,
	uint32 transit,
	const BMessage *message) {
	D_MOUSE(("VSTParameterView::MouseMoved()\n"));

	if (m_draggingParameter) {
		// get horizontal delta relative to start point
		ConvertToScreen(&point);
		float xDelta = point.x - m_lastDragPoint.x;
		float yDelta = m_lastDragPoint.y - point.y;
		m_lastDragPoint = point;
		// calculate resultant value change
		float xStep = xDelta / Bounds().Width();
		float yStep = yDelta / Bounds().Height();
		float step;
		if (fabs(xStep) > fabs(yStep)) {
			step = xStep;
		}
		else {
			step = yStep;
		}
		if (step == 0.0) {
			return;
		}
		if (m_fineGrained) {
			step /= 10.0f;
		}
		// and inform the parent view
		BMessage message(PARAMETER_CHANGED);
		message.AddInt32("parameterID", CurrentSelection());
		message.AddFloat("step", step);
		BMessenger messenger(Parent(), Window());
		messenger.SendMessage(&message, this);
	}
	else if (m_draggingList) {
		// fetch/store screen point; calculate distance travelled
		ConvertToScreen(&point);
		float yDelta = m_lastDragPoint.y - point.y;
		m_lastDragPoint = point;
		// constrain to scrollbar limits
		BScrollBar* vScroll = ScrollBar(B_VERTICAL);
		if (yDelta && vScroll) {
			float val = vScroll->Value();
			float min, max;
			vScroll->GetRange(&min, &max);
			if ((val + yDelta < min) || (val + yDelta > max)) {
				return;
			}
			ScrollBy(0.0, yDelta);
		}
	}
}

void VSTParameterView::MouseUp(
	BPoint point) {
	D_MOUSE(("VSTParameterView::MouseUp()\n"));

	m_draggingParameter = false;
	m_draggingList = false;
}

// END -- VSTParameterView.cpp --
