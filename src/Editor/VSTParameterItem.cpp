// VSTParameterItem.cpp

#include "VSTParameterItem.h"
#include "VSTPlugin.h"
#include "StringUtils.h"

// Interface Kit
#include <InterfaceDefs.h>
#include <View.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_ACCESS(x) //PRINT (x)
#define D_HOOK(x) //PRINT (x)
#define D_MESSAGE(x) //PRINT (x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

VSTParameterItem::VSTParameterItem(
	int32 parameterID,
	BString name,
	BString label,
	BString display)
	: BListItem(0, false),
	  m_parameterID(parameterID),
	  m_name(0),
	  m_label(0),
	  m_display(0) {
	D_ALLOC(("VSTParameterItem::VSTParameterItem()\n"));

	if (name.CountChars() > 0) {
		m_name = new char[32];
		trim_string(name);
		name.CopyInto(m_name, 0, 32);
	}
	if (label.CountChars() > 0) {
		m_label = new char[32];
		trim_string(label);
		label.CopyInto(m_label, 0, 32);
	}
	if (display.CountChars() > 0) {
		m_display = new char[32];
		trim_string(display);
		display << " ";
		display.CopyInto(m_display, 0, 32);
	}
}

VSTParameterItem::~VSTParameterItem() {
	D_ALLOC(("VSTParameterItem::~VSTParameterItem()\n"));

}

// -------------------------------------------------------- //
// BView Implementation
// -------------------------------------------------------- //

void VSTParameterItem::DrawItem(
	BView *owner,
	BRect itemRect,
	bool drawEverything) {
	D_HOOK(("VSTParameterItem::DrawItem()\n"));

	itemRect.InsetBy(1.0, 1.0);
	BRect textRect = itemRect.InsetByCopy(5.0, 0.0);

	font_height fh;
	owner->GetFontHeight(&fh);
	BPoint offset = textRect.LeftTop();
	offset.y += itemRect.Height() / 2 + fh.ascent / 2 ;

	if (IsSelected()) {
		// draw selection frame
		itemRect.InsetBy(1.0, 1.0);
		owner->SetDrawingMode(B_OP_COPY);
		owner->SetHighColor(127, 127, 127, 255);
		owner->StrokeRect(itemRect, B_SOLID_HIGH);
		itemRect.InsetBy(1.0, 1.0);
		owner->SetLowColor(63, 63, 63, 255);
		owner->FillRect(itemRect, B_SOLID_LOW);
		// draw strings
		owner->SetHighColor(0, 255, 0, 255);
		owner->SetDrawingMode(B_OP_OVER);
		if (m_name) {
			owner->DrawString(m_name, offset);
		}
		if (m_display) {
			offset.x += 2 * textRect.Width() / 3;
			m_displayOffset = offset;
			offset.x -= owner->StringWidth(m_display);
			owner->DrawString(m_display, offset);
		}
		if (m_label) {
			offset.x = textRect.left + 2 * textRect.Width() / 3;
			owner->DrawString(m_label, offset);
		}
	}
	else {
		if (drawEverything) {
			itemRect.InsetBy(1.0, 1.0);
			// clear background
			owner->SetDrawingMode(B_OP_COPY);
			owner->SetLowColor(0, 0, 0, 255);
			owner->FillRect(itemRect, B_SOLID_LOW);
		}
		// draw strings
		owner->SetHighColor(63, 203, 63, 255);
		owner->SetDrawingMode(B_OP_OVER);
		if (m_name) {
			owner->DrawString(m_name, offset);
		}
		if (m_display) {
			offset.x += 2 * textRect.Width() / 3;
			m_displayOffset = offset;
			offset.x -= owner->StringWidth(m_display);
			owner->DrawString(m_display, offset);
		}
		if (m_label) {
			offset.x = textRect.left + 2 * textRect.Width() / 3;
			owner->DrawString(m_label, offset);
		}
	}
}

void VSTParameterItem::Update(
	BView *owner,
	const BFont *font) {
	D_HOOK(("VSTParameterItem::Update()\n"));

	font_height fh;
	font->GetHeight(&fh);
	SetHeight(fh.ascent * 2 + fh.descent);
}

// -------------------------------------------------------- //
// Accessors
// -------------------------------------------------------- //

void VSTParameterItem::updateParameterDisplay(
	BView *owner,
	BString display) {
	D_ACCESS(("VSTParameterItem::updateParameterDisplay()\n"));

	char temp[32];
	if (display.CountChars() > 0) {
		trim_string(display);
		display << " ";
		display.CopyInto(temp, 0, 32);
	}

	if (strcmp(temp, m_display) == 0) {
		// nothing to do
		return;
	}

	BPoint offset;
	if (IsSelected()) {
		owner->SetLowColor(63, 63, 63, 255);
	}
	else {
		owner->SetLowColor(0, 0, 0, 255);
	}

	if (m_display) {
		font_height fh;
		owner->GetFontHeight(&fh);
		BRect r;
		r.left = m_displayOffset.x - owner->StringWidth(m_display);
		r.top = m_displayOffset.y - fh.ascent;
		r.right = m_displayOffset.x - 1.0;
		r.bottom = m_displayOffset.y + fh.descent;
		owner->SetDrawingMode(B_OP_COPY);
		owner->FillRect(r, B_SOLID_LOW);
	}

	if (display.CountChars() > 0) {
		strcpy(m_display, temp);
		if (IsSelected()) {
			owner->SetHighColor(0, 255, 0, 255);
		}
		else {
			owner->SetHighColor(63, 203, 63, 255);
		}
		offset = m_displayOffset;
		offset.x -= owner->StringWidth(m_display);
		owner->SetDrawingMode(B_OP_OVER);
		owner->DrawString(m_display, offset);
	}
}

// END -- VSTParameterView.cpp --
