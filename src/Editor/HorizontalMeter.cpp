// HorizontalMeter.cpp

#include "HorizontalMeter.h"

// Gnu C Library
#include <string.h>
// Interface Kit
#include <Bitmap.h>
#include <Window.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_ACCESS(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)
#define D_MESSAGE(x) //PRINT(x)
#define D_OPERATION(x) //PRINT(x)

// -------------------------------------------------------- //
// Constants
// -------------------------------------------------------- //

const bigtime_t
HorizontalMeter::AVERAGE_INTERVAL = 100 * 1000;

const float
HorizontalMeter::MARGIN = 4.0;

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

HorizontalMeter::HorizontalMeter(
	BRect frame)
	: BView(frame, "Horizontal Meter",
			B_FOLLOW_LEFT | B_FOLLOW_TOP,
			B_WILL_DRAW),
	  m_messageRunner(NULL),
	  m_bitmap(NULL),
	  m_peak(0.0),
	  m_average(0.0),
	  m_active(true),
	  m_enabled(false) {
	D_ALLOC(("HorizontalMeter::HorizontalMeter()\n"));

	SetViewColor(B_TRANSPARENT_COLOR);

	BRect r(Bounds());
	r.InsetBy(MARGIN, MARGIN);
	if (r.IntegerWidth() % 4) {
		float resizeBy = r.IntegerWidth() % 4;
		ResizeBy(-resizeBy, 0.0);
		r.right -= resizeBy;
	}

	m_width = r.IntegerWidth() / 4;
	r.right = r.left + m_width * 4;
	m_bitmap = new BBitmap(r, B_CMAP8);
	m_bitmap->Lock();
	char *bits = (char *)m_bitmap->Bits();
	for (int32 i = 0; i < m_bitmap->BitsLength(); i++) {
		*(bits++) = 0;
	}
	m_bitmap->Unlock();
}

HorizontalMeter::~HorizontalMeter() {
	D_ALLOC(("HorizontalMeter::~HorizontalMeter()\n"));

	if (m_messageRunner) {
		delete m_messageRunner;
		m_messageRunner = NULL;
	}

	if (m_bitmap) {
		delete m_bitmap;
		m_bitmap = NULL;
	}
}

// -------------------------------------------------------- //
// Accessors
// -------------------------------------------------------- //

void
HorizontalMeter::addPeak(
	float value) {
	D_ACCESS(("HorizontalMeter::addPeak(%f)\n", value));

	if (m_peak < value) {
		m_peak = value;
	}
}

void
HorizontalMeter::setPulseRate(
	float rate) {
	D_ACCESS(("HorizontalMeter::setPulseRate(%f)\n", rate));

	if (m_messageRunner) {
		m_messageRunner->SetInterval(1000000 / rate);
	}
}

// -------------------------------------------------------- //
// Operations
// -------------------------------------------------------- //

void
HorizontalMeter::activate(
	bool active) {
	D_OPERATION(("HorizontalMeter::clear()\n"));

	if (active != m_active) {
		m_active = active;
		m_peak = 0.0;
		Invalidate();
		if (m_active) {
			BMessenger messenger(this, Window());
			m_messageRunner = new BMessageRunner(messenger,
												 new BMessage(CALCULATE_AVERAGE),
												 AVERAGE_INTERVAL);
			if (m_messageRunner->InitCheck() != B_OK) {
				D_OPERATION((" -> BMessageRunner could not be allocated !\n"));
			}
		}
		else {
			delete m_messageRunner;
			m_messageRunner = NULL;
		}
	}
}

// -------------------------------------------------------- //
// BControl Implementation
// -------------------------------------------------------- //

void
HorizontalMeter::AttachedToWindow() {
	D_HOOK(("HorizontalMeter::AttachedToWindow()\n"));

	BMessenger messenger(this, Window());
	m_messageRunner = new BMessageRunner(messenger,
										 new BMessage(CALCULATE_AVERAGE),
										 AVERAGE_INTERVAL);
	if (m_messageRunner->InitCheck() != B_OK) {
		D_HOOK((" -> BMessageRunner could not be allocated !\n"));
	}
}

void
HorizontalMeter::Draw(
	BRect updateRect) {
	D_HOOK(("HorizontalMeter::Draw()\n"));

	BRect r(Bounds());

	rgb_color black = {0, 0, 0, 255};

	BeginLineArray(12 + 4 * (MARGIN - 2.0));
		AddLine(r.LeftTop(), r.RightTop(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		AddLine(r.LeftTop(), r.LeftBottom(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_1_TINT));
		AddLine(r.RightBottom(), r.RightTop(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_LIGHTEN_2_TINT));
		AddLine(r.RightBottom(), r.LeftBottom(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_LIGHTEN_2_TINT));
		r.InsetBy(1.0, 1.0);
		AddLine(r.LeftTop(), r.RightTop(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
		AddLine(r.LeftTop(), r.LeftBottom(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_2_TINT));
		AddLine(r.RightBottom(), r.RightTop(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_LIGHTEN_1_TINT));
		AddLine(r.RightBottom(), r.LeftBottom(),
				tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_LIGHTEN_1_TINT));
		for (int32 i = 0; i < MARGIN - 2; i++) {
			r.InsetBy(1.0, 1.0);
			AddLine(r.LeftTop(), r.RightTop(), black);
			AddLine(r.LeftTop(), r.LeftBottom(), black);
			AddLine(r.RightBottom(), r.RightTop(), black);
			AddLine(r.RightBottom(), r.LeftBottom(), black);
		}
	EndLineArray();

	r.InsetBy(1.0, 1.0);
	if (isEnabled()) {
		if (m_active) {
			DrawBitmapAsync(m_bitmap, r.LeftTop());
		}
		else {
			SetHighColor(0, 0, 0, 255);
			FillRect(r, B_SOLID_HIGH);
		}
	}
	else {
		SetHighColor(ui_color(B_PANEL_BACKGROUND_COLOR));
		FillRect(r, B_SOLID_HIGH);
	}
}

void
HorizontalMeter::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("HorizontalMeter::MessageReceived()\n"));

	switch (message->what) {
		case CALCULATE_AVERAGE: {
			D_MESSAGE((" -> CALCULATE_AVERAGE\n"));

			m_average *= 0.9;
			if (m_peak > m_average)
				m_average = m_peak;
			_updateBitmap();
			m_peak = 0.0;
			DrawBitmapAsync(m_bitmap, BPoint(MARGIN, MARGIN));
			Flush();
			break;
		}
		default: {
			BView::MessageReceived(message);
		}
	}
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

void
HorizontalMeter::_updateBitmap() {
	D_INTERNAL(("HorizontalMeter::_updateBitmap()\n"));

	m_bitmap->Lock();

	union {
		uchar uc[4];
		uint32 ui;
	} z, w, p, r;

	z.uc[0] = SEGMENT_COLOR;
	z.uc[1] = SEGMENT_COLOR;
	z.uc[2] = SEGMENT_COLOR;
	z.uc[3] = BG_COLOR;
	w.uc[0] = LIT_COLOR;
	w.uc[1] = SEGMENT_COLOR;
	w.uc[2] = LIT_COLOR;
	w.uc[3] = BG_COLOR;
	p.uc[0] = PEAK_COLOR;
	p.uc[1] = LIT_COLOR;
	p.uc[2] = PEAK_COLOR;
	p.uc[3] = BG_COLOR;
	r.uc[0] = CLIP_COLOR;
	r.uc[1] = CLIP_COLOR;
	r.uc[2] = CLIP_COLOR;
	r.uc[3] = BG_COLOR;

	int h = m_bitmap->Bounds().IntegerHeight();
	int limit = (int)(m_peak * m_width);
	if (limit > 64) {
		limit = 64;
	}
	uint32 rb = m_bitmap->BytesPerRow() / 4;
	uint32 *b = (uint32 *)m_bitmap->Bits();

	for (int ix = 0; ix < m_width; ix++) {
		uint32 *i = b + ix;
		for (int y = 0; y <= h; y++) {
			*i = (ix < limit) ? w.ui : z.ui;
			i += rb;
		}
	}

	if (m_peak >= 0.98) {
		uint32 *i = b + m_width - 1;
		for (int y = 0; y <= h; y++) {
			*i = r.ui;
			i += rb;
		}
	}
	else {
		uint32 *i = b + (int)(m_width * m_average);
		for (int y = 0; y <= h; y++) {
			*i = p.ui;
			i += rb;
		}
	}

	m_bitmap->Unlock();
}

// END -- HorizontalMeter.cpp --
