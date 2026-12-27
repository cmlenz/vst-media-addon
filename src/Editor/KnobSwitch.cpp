// KnobSwitch.cpp

#include "KnobSwitch.h"
#include "KnobSwitchBits.h"

// Interface Kit
#include <Bitmap.h>
#include <Window.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_INTERNAL(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// Internal Constants
// -------------------------------------------------------- //

static const float MOVEMENT_THRESHOLD = (float)2.0;

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

KnobSwitch::KnobSwitch(
	BRect frame,
	const char *name,
	uint32 resizeMask,
	uint32 flags)
	: BControl(frame, name, "", 0, resizeMask, flags),
	  m_pressed(false),
	  m_state(UP_STATE) {
	D_ALLOC(("KnobSwitch::KnobSwitch()\n"));

	SetViewColor(B_TRANSPARENT_COLOR);

	BRect r(0.0, 0.0, 15.0, 20.0);
	m_upBitmap = new BBitmap(r, B_COLOR_8_BIT);
	m_upBitmap->SetBits(UP_BITMAP, sizeof(UP_BITMAP), 0, B_COLOR_8_BIT);
	m_midBitmap = new BBitmap(r, B_COLOR_8_BIT);
	m_midBitmap->SetBits(MID_BITMAP, sizeof(MID_BITMAP), 0, B_COLOR_8_BIT);
	m_downBitmap = new BBitmap(r, B_COLOR_8_BIT);
	m_downBitmap->SetBits(DOWN_BITMAP, sizeof(DOWN_BITMAP), 0, B_COLOR_8_BIT);
	m_disabledBitmap = new BBitmap(r, B_COLOR_8_BIT);
	m_disabledBitmap->SetBits(DISABLED_BITMAP, sizeof(DISABLED_BITMAP), 0, B_COLOR_8_BIT);
}

KnobSwitch::~KnobSwitch() {
	D_ALLOC(("KnobSwitch::~KnobSwitch()\n"));

	delete m_upBitmap;
	delete m_midBitmap;
	delete m_downBitmap;
	delete m_disabledBitmap;
}

// -------------------------------------------------------- //
// BControl Implementation
// -------------------------------------------------------- //

void KnobSwitch::AttachedToWindow() {
	D_HOOK(("KnobSwitch::AttachedToWindow()\n"));

	// if target/looper wasn't set then default to window
	if (!Messenger().IsValid()) {
		SetTarget(0, Window());
	}
}

void KnobSwitch::Draw(
	BRect updateRect) {
	D_HOOK(("KnobSwitch::Draw()\n"));

	SetDrawingMode(B_OP_COPY);

	if (!IsEnabled()) {
		DrawBitmapAsync(m_disabledBitmap, BPoint(0, 0));
		return;
	}

	switch (m_state) {
		case UP_STATE: {
			DrawBitmapAsync(m_upBitmap, BPoint(0, 0));
			break;
		}
		case MID_STATE: {
			DrawBitmapAsync(m_midBitmap, BPoint(0, 0));
			break;
		}
		case DOWN_STATE: {
			DrawBitmapAsync(m_downBitmap, BPoint(0, 0));
			break;
		}
	}
}

void KnobSwitch::GetPreferredSize(
	float *width,
	float *height) {
	D_HOOK(("KnobSwitch::GetPreferredSize()\n"));

	BRect bounds;
	if (m_upBitmap) {
		bounds = m_upBitmap->Bounds();
	}
	else {
		bounds = Bounds();
	}
	*width = bounds.IntegerWidth();
	*height = bounds.IntegerHeight();
}

void KnobSwitch::KeyDown(
	const char *bytes,
	int32 numBytes) {
	D_HOOK(("KnobSwitch::KeyDown()\n"));

	BControl::KeyDown(bytes, numBytes);
	Invalidate();
}

void KnobSwitch::MouseDown(
	BPoint point) {
	D_HOOK(("KnobSwitch::MouseDown()\n"));

	if (!IsEnabled())
		return;

	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS | B_SUSPEND_VIEW_FOCUS | B_NO_POINTER_HISTORY);
	m_pressed = true;
	m_movedSinceClick = false;
	m_clickPoint = point;
	m_stateWhenPressed = m_state;
	m_state = MID_STATE;
	Invalidate();
}

void KnobSwitch::MouseMoved(
	BPoint point,
	uint32 transit,
	const BMessage *message) {

	if (!m_movedSinceClick
	 && ((fabs(point.x - m_clickPoint.x) > MOVEMENT_THRESHOLD)
	 || (fabs(point.y - m_clickPoint.y) > MOVEMENT_THRESHOLD))) {
		m_movedSinceClick = true;
	}

	if (m_pressed) {
		int32 state = _getStateForPosition(point);
		if (state != m_state) {
			m_state = state;
			Invalidate();
		}
	}
}

void KnobSwitch::MouseUp(
	BPoint point) {
	D_ALLOC(("KnobSwitch::MouseUp()\n"));

	if (m_pressed) {
		m_pressed = false;
		int32 state = _getStateForPosition(point);
		if (!m_movedSinceClick || state != m_stateWhenPressed) {
			SetValue(!Value());
			Invoke();
		}
	}
}

void KnobSwitch::SetValue(
	int32 value) {
	D_HOOK(("KnobSwitch::SetValue()\n"));

	m_state = value ? DOWN_STATE : UP_STATE;
	BControl::SetValue(value);
}

// -------------------------------------------------------- //
// Internal Methods
// -------------------------------------------------------- //

int32 KnobSwitch::_getStateForPosition(
	BPoint point) {
	D_INTERNAL(("KnobSwitch::_getStateForPosition()\n"));

	if (point.y < (Bounds().top + (Bounds().Height() / 3.0))) {
		return UP_STATE;
	}
	if (point.y > (Bounds().bottom - (Bounds().Height() / 3.0))) {
		return DOWN_STATE;
	}
	return MID_STATE;
}

// END -- KnobSwitch.cpp --
