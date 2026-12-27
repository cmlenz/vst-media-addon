// VSTEditorView.cpp

#include "VSTEditorView.h"
#include "VSTParameterView.h"
#include "VSTDefs.h"
#include "VerticalFader.h"
#include "HorizontalMeter.h"
#include "KnobSwitch.h"
#include "BitmapButton.h"
#include "BypassButtonBits.h"
#include "MuteButtonBits.h"
#include "AudioMaster.h"
#include "VSTPlugin.h"
#include "VSTParameter.h"

// Interface Kit
#include <Bitmap.h>
#include <InterfaceDefs.h>
#include <ScrollView.h>
#include <Window.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)
#define D_MESSAGE(x) //PRINT(x)

// -------------------------------------------------------- //
// Static Data Initialization
// -------------------------------------------------------- //

BRect VSTEditorView::s_normalBounds =
	BRect(0.0, 0.0, 300.0, 150.0);

BRect VSTEditorView::s_expandedBounds =
	BRect(0.0, 0.0, 300.0, 300.0);

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

VSTEditorView::VSTEditorView(
	BRect frame,
	VSTPlugin *plugIn,
	AEffect *effect)
	: BView(frame, "VSTEditorView", B_FOLLOW_ALL_SIDES, B_WILL_DRAW),
	  m_plugIn(plugIn),
	  m_effect(effect) {
	D_ALLOC(("VSTEditorView::VSTEditorView()\n"));

	SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));

	// adapt to the current font size
	s_normalBounds.right = 10.0 + 40.0 * StringWidth("n") + 100.0 + B_V_SCROLL_BAR_WIDTH;
	s_expandedBounds.right = s_normalBounds.right;

	float width, height;
	BRect r;

	// add the vertical fader
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	m_fader = new VerticalFader(r);
	m_fader->GetPreferredSize(&width, &height);
	m_fader->ResizeTo(width, height);
	m_fader->MoveTo(r.right - width, r.top);
	m_fader->setValue(0.0f);
	m_fader->SetEnabled(false);
	m_fader->SetMessage(new BMessage(VerticalFader::PARAMETER_CHANGED));
	AddChild(m_fader);

	// add the parameter list view
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	r.right = m_fader->Frame().left - 10.0 - B_V_SCROLL_BAR_WIDTH;
	r.bottom = m_fader->Frame().bottom - 4.0; // pixel width of 'fancy border'
	m_parameterView = new VSTParameterView(r, m_plugIn);
	BScrollView *scrollView = new BScrollView("ScrollView", m_parameterView,
											  B_FOLLOW_LEFT | B_FOLLOW_TOP,
											  B_WILL_DRAW, false, true);
	m_parameterView->SetSelectionMessage(new BMessage(VSTParameterView::PARAMETER_SELECTED));
	AddChild(scrollView);

	// add the 'expanding' knob switch
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	KnobSwitch *knob = new KnobSwitch(r, "Knob", B_FOLLOW_NONE, B_WILL_DRAW);
	knob->GetPreferredSize(&width, &height);
	knob->ResizeTo(width, height);
	knob->MoveTo(m_fader->Frame().left - 1.0,
				 scrollView->Frame().bottom + 10.0);
	knob->SetMessage(new BMessage(KnobSwitch::PRESSED));
	knob->SetEnabled(false);
	AddChild(knob);

	// add the mute button
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	BControl *mute = _createMuteButton(r);
	mute->MoveTo(scrollView->Frame().right - mute->Frame().Width() - 5.0,
				 knob->Frame().bottom - mute->Frame().Height());
	if (m_plugIn->isMuted()) {
		mute->SetValue(B_CONTROL_ON);
	}
	AddChild(mute);

	// add the bypass button
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	BControl *bypass = _createBypassButton(r);
	bypass->MoveTo(mute->Frame().left - bypass->Frame().Width() - 5.0,
				   knob->Frame().bottom - bypass->Frame().Height());
	if (m_plugIn->isBypass()) {
		bypass->SetValue(B_CONTROL_ON);
	}
	AddChild(bypass);

	s_normalBounds.bottom = bypass->Frame().bottom + 5.0;

	// add the horizontal meter
	r = NormalBounds();
	r.InsetBy(5.0, 5.0);
	r.right = bypass->Frame().left - 10.0;
	r.top = scrollView->Frame().bottom + 10.0;
	m_meter = new HorizontalMeter(r);
	if (m_effect->flags & effFlagsHasVu) {
		m_meter->setEnabled(true);
	}
	AddChild(m_meter);
}

VSTEditorView::~VSTEditorView() {
	D_ALLOC(("VSTEditorView::~VSTEditorView()\n"));

}

// -------------------------------------------------------- //
// BView Implementation
// -------------------------------------------------------- //

void VSTEditorView::AttachedToWindow() {
	D_HOOK(("VSTEditorView::AttachedToWindow()\n"));

	BControl *c = 0;

	c = dynamic_cast<BControl *>(FindView("Knob"));
	if (c) {
		c->SetTarget(this);
	}
	c = dynamic_cast<BControl *>(FindView("Mute Button"));
	if (c) {
		c->SetTarget(this);
	}
	c = dynamic_cast<BControl *>(FindView("Bypass Button"));
	if (c) {
		c->SetTarget(this);
	}

	m_parameterView->SetTarget(this);
	m_fader->SetTarget(this);

	// adapt the meters update rate to the actual
	// sample rate & block size of the node
	float sampleRate = AudioMaster::getSampleRateFor(m_effect);
	size_t blockSize = AudioMaster::getBlockSizeFor(m_effect);
	if ((sampleRate > 0.0) && (blockSize > 0)) {
		m_meter->setPulseRate(sampleRate / blockSize);
	}
}

void VSTEditorView::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("VSTEditorView::MessageReceived()\n"));

	switch (message->what) {
		case BYPASS_PRESSED: {
			D_MESSAGE((" -> BYPASS_PRESSED\n"));

			BitmapButton *bb = 0;
			if (message->FindPointer("source",
									 reinterpret_cast<void **>(&bb)) != B_OK) {
				return;
			}
			int32 bypass = bb->Value();
			m_meter->activate(!bypass);
			m_plugIn->setBypass(bypass);
			// tell the node
			AudioMaster::callback(m_effect, audioMasterAutomate,
								  m_plugIn->countParameters() + VSTParameter::BYPASS,
								  0, 0, bypass);
			break;
		}
		case MUTE_PRESSED: {
			D_MESSAGE((" -> MUTE_PRESSED\n"));

			BitmapButton *bb = 0;
			if (message->FindPointer("source",
									 reinterpret_cast<void **>(&bb)) != B_OK) {
				return;
			}
			int32 muted = bb->Value();
			m_meter->activate(!muted);
			m_plugIn->setMuted(muted);
			// tell the node
			AudioMaster::callback(m_effect, audioMasterAutomate,
								  m_plugIn->countParameters() + VSTParameter::MUTE,
								  0, 0, muted);
			break;
		}
		case VSTParameterView::PARAMETER_SELECTED: {
			D_MESSAGE((" -> VSTParameterView::PARAMETER_SELECTED\n"));

			int32 parameterID;
			if (message->FindInt32("index", &parameterID) != B_OK) {
				return;
			}
			float value = m_effect->getParameter(m_effect, parameterID);
			m_fader->SetEnabled(true);
			m_fader->setValue(value);
			m_fader->Invalidate();
			break;
		}
		case VSTParameterView::PARAMETER_CHANGED: {
			D_MESSAGE((" -> VSTParameterView::PARAMETER_CHANGED\n"));

			int32 parameterID;
			if (message->FindInt32("parameterID", &parameterID) != B_OK) {
				return;
			}
			float step;
			if (message->FindFloat("step", &step) != B_OK) {
				return;
			}
			float value = m_fader->getValue() + step;
			m_fader->setValue(value);
			m_fader->Invalidate();
			message->SendReply(message);
			// tell the node
			AudioMaster::callback(m_effect, audioMasterAutomate, parameterID,
								  0, 0, value);
			break;
		}
		case VerticalFader::PARAMETER_CHANGED: {
			D_MESSAGE((" -> VerticalFader::PARAMETER_CHANGED\n"));

			float value;
			if (message->FindFloat("value", &value) != B_OK) {
				return;
			}
			int32 parameterID = m_parameterView->CurrentSelection();
			m_effect->setParameter(m_effect, parameterID, value);
			BMessage message(VSTParameterView::PARAMETER_CHANGED);
			message.AddInt32("parameterID", parameterID);
			Window()->PostMessage(&message, m_parameterView);
			// tell the node
			AudioMaster::callback(m_effect, audioMasterAutomate, parameterID,
								  0, 0, value);
			break;
		}
		case KnobSwitch::PRESSED: {
			D_MESSAGE((" -> KnobSwitch::PRESSED\n"));

			KnobSwitch *knob = 0;
			if (message->FindPointer("source",
									 reinterpret_cast<void **>(&knob)) == B_OK) {
				int32 expanded = knob->Value();
				if (expanded) {
					Window()->ResizeTo(ExpandedBounds().Width(),
									   ExpandedBounds().Height());
				}
				else {
					Window()->ResizeTo(NormalBounds().Width(),
									   NormalBounds().Height());
				}
			}
			break;
		}
		case VSTDefs::VST_UPDATE_VU: {
			D_MESSAGE((" -> VSTDefs::VST_UPDATE_VU\n"));

			int32 peak = 0;
			if (message->FindInt32("peak", &peak) == B_OK) {
				m_meter->addPeak(peak / 32767.0f);
				m_meter->Invalidate();
			}
			break;
		}
		case VSTDefs::VST_SET_VU_RATE: {
			D_MESSAGE((" -> VSTDefs::VST_SET_VU_RATE\n"));
			float rate;
			if (message->FindFloat("vu_rate", &rate) != B_OK) {
				D_MESSAGE((" -> vu_rate not found in message\n"));
				break;
			}
			D_MESSAGE((" -> set horizontal meter pulse rate to %f\n", rate));
			m_meter->setPulseRate(rate);
			break;
		}
		case VSTDefs::VST_UPDATE_DISPLAY: {
			D_MESSAGE((" -> VSTDefs::VST_UPDATE_DISPLAY\n"));

			// notify the parameter list view
			BMessage updateMsg(VSTParameterView::PARAMETER_CHANGED);
			m_parameterView->MessageReceived(&updateMsg);
			// update fader if necessary
			int32 selectedParam = m_parameterView->CurrentSelection();
			if (selectedParam < m_plugIn->countParameters()) {
				float value = m_effect->getParameter(m_effect, selectedParam);
				m_fader->setValue(value);
				m_fader->Invalidate();
			}
			BitmapButton *bb;
			bb = dynamic_cast<BitmapButton *>(FindView("Bypass Button"));
			if (bb && (bb->Value() != m_plugIn->isBypass())) {
				bb->SetValue(m_plugIn->isBypass());
				bb->Invalidate();
			}
			bb = dynamic_cast<BitmapButton *>(FindView("Mute Button"));
			if (bb && (bb->Value() != m_plugIn->isMuted())) {
				bb->SetValue(m_plugIn->isMuted());
				bb->Invalidate();
			}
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

BControl *VSTEditorView::_createMuteButton(
	BRect frame) {
	D_INTERNAL(("VSTEditorView::_createMuteButton()\n"));

	BRect r(0.0, 0.0, MUTE_WIDTH - 1, MUTE_HEIGHT - 1);
	BBitmap *onBitmap = new BBitmap(r, MUTE_COLOR_SPACE);
	onBitmap->SetBits(MUTE_ON_BITMAP, 960, 0, MUTE_COLOR_SPACE);
	BBitmap *offBitmap = new BBitmap(r, MUTE_COLOR_SPACE);
	offBitmap->SetBits(MUTE_OFF_BITMAP, 960, 0, MUTE_COLOR_SPACE);
	BBitmap *onPressedBitmap = new BBitmap(r, MUTE_COLOR_SPACE);
	onPressedBitmap->SetBits(MUTE_ON_PRESSED_BITMAP, 960, 0, MUTE_COLOR_SPACE);
	BBitmap *offPressedBitmap = new BBitmap(r, MUTE_COLOR_SPACE);
	offPressedBitmap->SetBits(MUTE_OFF_PRESSED_BITMAP, 960, 0, MUTE_COLOR_SPACE);

	BitmapButton *bb = new BitmapButton(r, "Mute Button", new BMessage(MUTE_PRESSED),
										onBitmap, offBitmap, onPressedBitmap,
										offPressedBitmap);
	float width, height;
	bb->GetPreferredSize(&width, &height);
	bb->ResizeTo(width, height);
	return bb;
}

BControl *VSTEditorView::_createBypassButton(
	BRect frame) {
	D_INTERNAL(("VSTEditorView::_createBypassButton()\n"));

	BRect r(0.0, 0.0, BYPASS_WIDTH - 1, BYPASS_HEIGHT - 1);
	BBitmap *onBitmap = new BBitmap(r, BYPASS_COLOR_SPACE);
	onBitmap->SetBits(BYPASS_ON_BITMAP, 960, 0, BYPASS_COLOR_SPACE);
	BBitmap *offBitmap = new BBitmap(r, BYPASS_COLOR_SPACE);
	offBitmap->SetBits(BYPASS_OFF_BITMAP, 960, 0, BYPASS_COLOR_SPACE);
	BBitmap *onPressedBitmap = new BBitmap(r, BYPASS_COLOR_SPACE);
	onPressedBitmap->SetBits(BYPASS_ON_PRESSED_BITMAP, 960, 0, BYPASS_COLOR_SPACE);
	BBitmap *offPressedBitmap = new BBitmap(r, BYPASS_COLOR_SPACE);
	offPressedBitmap->SetBits(BYPASS_OFF_PRESSED_BITMAP, 960, 0, BYPASS_COLOR_SPACE);

	BitmapButton *bb = new BitmapButton(r, "Bypass Button", new BMessage(BYPASS_PRESSED),
										onBitmap, offBitmap, onPressedBitmap,
										offPressedBitmap);
	float width, height;
	bb->GetPreferredSize(&width, &height);
	bb->ResizeTo(width, height);
	return bb;
}

BControl *VSTEditorView::_createSaveButton(
	BRect frame) {
	D_INTERNAL(("VSTEditorView::_createSaveButton()\n"));

/*	BRect r(0.0, 0.0, SAVE_WIDTH - 1, SAVE_HEIGHT - 1);
	BBitmap *enabledBitmap = new BBitmap(r, SAVE_COLOR_SPACE);
	enabledBitmap->SetBits(SAVE_ENABLED_BITMAP, 960, 0, SAVE_COLOR_SPACE);
	BBitmap *disabledBitmap = new BBitmap(r, SAVE_COLOR_SPACE);
	disabledBitmap->SetBits(SAVE_DISABLED_BITMAP, 960, 0, SAVE_COLOR_SPACE);
	BBitmap *pressedBitmap = new BBitmap(r, SAVE_COLOR_SPACE);
	pressedBitmap->SetBits(SAVE_PRESSED_BITMAP, 960, 0, SAVE_COLOR_SPACE);

	BitmapButton *bb = new BitmapButton(r, "Save Button", new BMessage(SAVE_PRESSED),
										enabledBitmap, disabledBitmap, pressedBitmap);
	float width, height;
	bb->GetPreferredSize(&width, &height);
	bb->ResizeTo(width, height);
	return bb;*/
	return 0;
}

// END -- VSTEditorView.cpp --
