// VerticalFader.cpp

#include "VerticalFader.h"
#include "VerticalFaderBits.h"

// Interface Kit
#include <Bitmap.h>
#include <Window.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_ACCESS(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

VerticalFader::VerticalFader(
	BRect frame)
	: BControl(frame, "Vertical Fader", "", new BMessage(PARAMETER_CHANGED),
			   B_FOLLOW_LEFT | B_FOLLOW_TOP,
			   B_WILL_DRAW),
	  m_value(0.5f) {
	D_ALLOC(("VerticalFader::VerticalFader()\n"));

	SetViewColor(B_TRANSPARENT_COLOR);

	BRect r(0.0, 0.0, 11.0, 10.0);
	m_handleBitmap = new BBitmap(r, B_CMAP8);
	m_handleBitmap->SetBits(HANDLE_BITMAP, 132, 0, B_CMAP8);
	r.Set(0.0, 0.0, 15.0, 99.0);
	m_bodyBitmap = new BBitmap(r, B_CMAP8);
	m_bodyBitmap->SetBits(BODY_BITMAP, 1600, 0, B_CMAP8);
	m_greenBodyBitmap = new BBitmap(r, B_CMAP8);
	m_greenBodyBitmap->SetBits(GREEN_BODY_BITMAP, 1600, 0, B_CMAP8);
	m_disabledBodyBitmap = new BBitmap(r, B_CMAP8);
	m_disabledBodyBitmap->SetBits(DISABLED_BODY_BITMAP, 1600, 0, B_CMAP8);

	m_innerRect = m_bodyBitmap->Bounds();
	m_innerRect.InsetBy(2.0, 2.0);
	m_innerRect.bottom -= m_handleBitmap->Bounds().Height();
	m_handleRect = m_handleBitmap->Bounds();
	m_handleRect.OffsetTo(m_innerRect.LeftTop());

	m_preferredSize = m_bodyBitmap->Bounds();
}

VerticalFader::~VerticalFader() {
	D_ALLOC(("VerticalFader::~VerticalFader()\n"));

	delete m_handleBitmap;
	delete m_bodyBitmap;
}

// -------------------------------------------------------- //
// Accessors
// -------------------------------------------------------- //

bool VerticalFader::setValue(
	float value) {
	D_ACCESS(("VerticalFader::setValue(%f)\n", value));

	if (value > 1.0f) {
		value = 1.0f;
	}
	else if (value < 0.0f) {
		value = 0.0f;
	}

	if (value != m_value) {
		m_value = value;
		float offset = m_innerRect.Height() * m_value;
		m_handleRect.OffsetTo(m_handleRect.left,
							  m_innerRect.bottom - offset);
		BMessage message(*Message());
		message.AddFloat("value", m_value);
		Invoke(&message);
		return true;
	}

	return false;
}

// -------------------------------------------------------- //
// BControl Implementation
// -------------------------------------------------------- //

void VerticalFader::AttachedToWindow() {
	D_HOOK(("VerticalFader::AttachedToWindow()\n"));

}

void VerticalFader::Draw(
	BRect updateRect) {
	D_HOOK(("VerticalFader::Draw()\n"));

	if (IsEnabled() && m_bodyBitmap && m_greenBodyBitmap) {
		BRect r = Bounds();
		r.bottom = m_handleRect.top + m_handleRect.Height() / 2.0;
		DrawBitmapAsync(m_bodyBitmap, r, r);
		r.top = r.bottom + 1.0;
		r.bottom = Bounds().bottom;
		DrawBitmapAsync(m_greenBodyBitmap, r, r);
	}

	if (!IsEnabled() && m_disabledBodyBitmap) {
		BRect r = Bounds();
		DrawBitmapAsync(m_disabledBodyBitmap, r.LeftTop());
	}

	if (m_handleBitmap) {
		SetDrawingMode(B_OP_OVER);
		DrawBitmapAsync(m_handleBitmap, m_handleRect.LeftTop());
	}
}

void VerticalFader::GetPreferredSize(
	float *width,
	float *height) {
	D_HOOK(("VerticalFader::GetPreferredSize()\n"));

	*width = m_preferredSize.Width();
	*height = m_preferredSize.Height();
}

void VerticalFader::MouseDown(
	BPoint point) {
	D_HOOK(("VerticalFader::MouseDown()\n"));

	if (!IsEnabled()) {
		return;
	}

	if (!m_handleRect.Contains(point)) {
		point.y -= m_innerRect.top + m_handleRect.Height() / 2.0f;
		setValue(1.0f - (point.y / m_innerRect.Height()));
		Invalidate();
	}

	int32 buttons;
	Window()->CurrentMessage()->FindInt32("buttons", &buttons);

	SetMouseEventMask(B_POINTER_EVENTS, B_LOCK_WINDOW_FOCUS);
	BMessage message(DRAGGED);
	DragMessage(&message, BRect(0.0, 0.0, -1.0, 0.0), this);
}

void VerticalFader::MouseMoved(
	BPoint point,
	uint32 transit,
	const BMessage *message) {
	D_HOOK(("VerticalFader::MouseMoved()\n"));

	if (!message) {
		return;
	}

	switch (message->what) {
		case DRAGGED: {
			point.y -= m_innerRect.top + m_handleRect.Height() / 2.0f;
			setValue(1.0f - (point.y / m_innerRect.Height()));
			Invalidate();
			break;
		}
	}
}

void VerticalFader::MouseUp(
	BPoint point) {
	D_HOOK(("VerticalFader::MouseUp()\n"));

}

// END -- VerticalFader.cpp --
