// AboutView.cpp

#include "AboutView.h"

// Application Kit
#include <Application.h>
#include <Messenger.h>
// Interface Kit
#include <Font.h>

static const char *const kAboutLines[] = {
	"vst.media_addon",
	"Version 0.5.0dev",
	"\xC2\xA9 1999-2001 Christopher Lenz",
	"VST PlugIn Technology by Steinberg"
};

static const int kLineCount = sizeof(kAboutLines) / sizeof(kAboutLines[0]);
static const float kMargin = 15.0f;
static const float kLineGap = 5.0f;

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

AboutView::AboutView()
	: BView(DEFAULT_SIZE, "About View",
			B_FOLLOW_ALL_SIDES, B_WILL_DRAW) {

	SetViewColor(255, 255, 255, 255);
	SetHighColor(0, 0, 0, 255);
	SetFont(be_plain_font);

	float width = 0.0f;
	for (int i = 0; i < kLineCount; ++i) {
		float lineWidth = StringWidth(kAboutLines[i]);
		if (lineWidth > width)
			width = lineWidth;
	}

	font_height fh;
	GetFontHeight(&fh);
	float lineHeight = fh.ascent + fh.descent + fh.leading;
	ResizeTo(width + 2 * kMargin,
			 kLineCount * lineHeight + (kLineCount - 1) * kLineGap + 2 * kMargin);
}

AboutView::~AboutView() {
	be_app_messenger.SendMessage(WINDOW_CLOSED);
}

// -------------------------------------------------------- //
// BView Implementation
// -------------------------------------------------------- //

void AboutView::Draw(
	BRect /*updateRect*/) {

	font_height fh;
	GetFontHeight(&fh);
	BPoint p = Bounds().LeftTop();
	p.y += kMargin + fh.ascent;
	for (int i = 0; i < kLineCount; ++i) {
		p.x = Bounds().left + (Bounds().Width() - StringWidth(kAboutLines[i])) / 2;
		DrawString(kAboutLines[i], p);
		p.y += fh.ascent + fh.descent + fh.leading + kLineGap;
	}
}

// -------------------------------------------------------- //
// Internal Constants
// -------------------------------------------------------- //

const BRect AboutView::DEFAULT_SIZE(0.0, 0.0, 250.0, 150.0);

// END -- AboutView.cpp --
