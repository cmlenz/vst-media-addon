// BitmapButton.cpp

#include "BitmapButton.h"

#include <Bitmap.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

BitmapButton::BitmapButton(
	BRect frame,
	const char *name,
	BMessage *message,
	BBitmap *onBitmap,
	BBitmap *offBitmap,
	BBitmap *onPressedBitmap,
	BBitmap *offPressedBitmap)
	: BControl(frame, name, "", message, B_FOLLOW_LEFT | B_FOLLOW_TOP,
			   B_WILL_DRAW),
	  m_onBitmap(onBitmap),
	  m_offBitmap(offBitmap),
	  m_onPressedBitmap(onPressedBitmap),
	  m_offPressedBitmap(offPressedBitmap),
	  m_pressed(false),
	  m_tracking(false) {
	D_ALLOC(("BitmapButton::BitmapButton()\n"));

	SetViewColor(B_TRANSPARENT_COLOR);
	SetValue(B_CONTROL_OFF);
	if (m_onBitmap) {
		m_preferredSize = m_onBitmap->Bounds();
	}
}

BitmapButton::BitmapButton(
	BRect frame,
	const char *name,
	BMessage *message,
	BBitmap *enabledBitmap,
	BBitmap *disabledBitmap,
	BBitmap *pressedBitmap)
	: BControl(frame, name, "", message, B_FOLLOW_NONE, B_WILL_DRAW),
	  m_onBitmap(enabledBitmap),
	  m_offBitmap(disabledBitmap),
	  m_onPressedBitmap(pressedBitmap),
	  m_offPressedBitmap(0),
	  m_pressed(false),
	  m_tracking(false) {
	D_ALLOC(("BitmapButton::BitmapButton()\n"));

	SetViewColor(B_TRANSPARENT_COLOR);
	SetValue(B_CONTROL_OFF);
}

BitmapButton::~BitmapButton() {
	D_ALLOC(("BitmapButton::~BitmapButton()\n"));

	delete m_onBitmap;
	delete m_offBitmap;
	delete m_onPressedBitmap;
	delete m_offPressedBitmap;
}

// -------------------------------------------------------- //
// BControl Implementation
// -------------------------------------------------------- //

void BitmapButton::AttachedToWindow() {
	D_HOOK(("BitmapButton::AttachedToWindow()\n"));

}

void BitmapButton::Draw(
	BRect updateRect) {
	D_HOOK(("BitmapButton::Draw()\n"));

	if (!IsEnabled()) {
		if (m_offBitmap) {
			DrawBitmapAsync(m_offBitmap);
		}
	}
	if (!m_pressed) {
		if (Value() == B_CONTROL_ON) {
			if (m_onBitmap) {
				DrawBitmapAsync(m_onBitmap);
			}
		}
		else {
			if (m_offBitmap) {
				DrawBitmapAsync(m_offBitmap);
			}
		}
	}
	else {
		if (Value() == B_CONTROL_ON) {
			if (m_offPressedBitmap) {
				DrawBitmapAsync(m_offPressedBitmap);
			}
		}
		else {
			if (m_onPressedBitmap) {
				DrawBitmapAsync(m_onPressedBitmap);
			}
		}
	}
}

void BitmapButton::GetPreferredSize(
	float *width,
	float *height) {
	D_HOOK(("BitmapButton::GetPreferredSize()\n"));

	*width = m_preferredSize.Width();
	*height = m_preferredSize.Height();
}

void BitmapButton::MouseDown(BPoint) {
	D_HOOK(("BitmapButton::MouseDown()\n"));

	if (IsEnabled()) {
		SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
		m_pressed = true;
		m_tracking = true;
		Invalidate();
	}
}

void BitmapButton::MouseMoved(
	BPoint point,
	uint32 transit,
	const BMessage *message) {
	D_HOOK(("BitmapButton::MouseMoved()\n"));

	if (!m_tracking || !IsEnabled()) {
		return;
	}

	switch (transit) {
		case B_ENTERED_VIEW: {
			m_pressed = true;
			break;
		}
		case B_EXITED_VIEW: {
			m_pressed = false;
			break;
		}
	}
	Invalidate();
}

void BitmapButton::MouseUp(
	BPoint point) {
	D_HOOK(("BitmapButton::MouseUp()\n"));

	if (!m_tracking || !IsEnabled()) {
		return;
	}

	m_pressed = false;
	m_tracking = false;

	if (Bounds().Contains(point)) {
		if (Value() == B_CONTROL_OFF) {
			SetValue(B_CONTROL_ON);
		}
		else {
			SetValue(B_CONTROL_OFF);
		}
		Invoke();
		Invalidate();
	}
}

// END -- BitmapButton.cpp --
