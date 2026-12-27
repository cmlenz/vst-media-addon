// PreferencesView.cpp

#include "PreferencesView.h"
#include "PluginListItem.h"
#include "PluginListView.h"
#include "Preferences.h"
#include "VSTDefs.h"
#include "VSTIcons.h"
#include "aeffectx.h"

// Application Kit
#include <Application.h>
// Interface Kit
#include <Alert.h>
#include <Bitmap.h>
#include <Box.h>
#include <Button.h>
#include <InterfaceDefs.h>
#include <ScrollView.h>
#include <TextControl.h>
#include <Window.h>
// Media Kit
#include <MediaAddOn.h>
// Storage Kit
#include <Directory.h>
#include <FilePanel.h>
#include <FindDirectory.h>
#include <Mime.h>
#include <Path.h>
#include <Volume.h>
// Translation Kit
#include <TranslationUtils.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_DRAW(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)
#define D_MESSAGE(x) //PRINT(x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

PreferencesView::PreferencesView(
	BRect frame)
	: BView(frame, "PreferencesView",
			B_FOLLOW_ALL_SIDES, B_WILL_DRAW | B_DRAW_ON_CHILDREN),
	  m_plugInIcon(0) {
	D_ALLOC(("PreferencesView::PreferencesView()\n"));

	SetViewColor(ui_color(B_PANEL_BACKGROUND_COLOR));

	_addButtons();
	_addBox();
}

PreferencesView::~PreferencesView() {
	D_ALLOC(("PreferencesView::~PreferencesView()\n"));

}

// -------------------------------------------------------- //
// BView Implementation
// -------------------------------------------------------- //

void
PreferencesView::AttachedToWindow() {
	D_HOOK(("PreferencesView::AttachedToWindow()\n"));

	m_defaultsButton->SetTarget(this, Window());
	m_revertButton->SetTarget(this, Window());
	m_revertButton->SetEnabled(false);
	m_aboutButton->SetTarget(0, be_app);

	m_listView->SetTarget(this, Window());
	m_addButton->SetTarget(this, Window());
	m_removeButton->SetTarget(this, Window());
	m_removeButton->SetEnabled(false);

	// acquire directory from the settings file and set the text-control
	// accordingly
	Preferences *prefs = Preferences::getInstance();
	if (prefs) {
		char path[B_PATH_NAME_LENGTH];
		prefs->getPath(path);
		m_directoryControl->SetText(path);
		m_initialPath = path;
		BDirectory dir(path);
		m_listView->setDirectory(&dir);
	}
	m_directoryControl->SetTarget(this, Window());
	m_browseButton->SetTarget(this, Window());
}

void
PreferencesView::Draw(
	BRect updateRect) {
	D_DRAW(("PreferencesView::Draw()\n"));

	rgb_color white = {255, 255, 255, 255};
	rgb_color gray  = tint_color(ui_color(B_PANEL_BACKGROUND_COLOR), B_DARKEN_3_TINT);

	BRect r = Bounds();

	BeginLineArray(4);
		AddLine(r.LeftTop(), r.RightTop(), white);
		AddLine(r.LeftTop(), r.LeftBottom(), white);
		AddLine(r.RightBottom(), r.RightTop(), gray);
		AddLine(r.RightBottom(), r.LeftBottom(), gray);
	EndLineArray();

	r.left = m_preferencesBox->ConvertToParent(m_directoryControl->Frame()).left;
	r.right = m_preferencesBox->ConvertToParent(m_browseButton->Frame()).right;
	r.top = m_preferencesBox->ConvertToParent(m_browseButton->Frame()).top - 10.0;
	r.bottom = r.top + 1.0;

	BeginLineArray(2);
		AddLine(r.LeftTop(), r.RightTop(), gray);
		AddLine(r.LeftBottom(), r.RightBottom(), white);
	EndLineArray();

	SetDrawingMode(B_OP_OVER);

	PluginListItem *item = dynamic_cast<PluginListItem *>
						   (m_listView->ItemAt(m_listView->CurrentSelection()));
	if (item) {
		int32 more = m_listView->CurrentSelection(1);
		if (more < 0) {
			// only one plug selected, display the info
			_drawPluginInfo(item);
			return;
		}
	}

	_drawGeneralInfo();
}

void PreferencesView::GetPreferredSize(
	float *width,
	float *height) {
	D_HOOK(("PreferencesView::GetPreferredSize()\n"));

	font_height fh;
	GetFontHeight(&fh);

	*width = 65.0 + FindView("ScrollView")->Frame().Width()
				  + StringWidth("m VST Offline Mode is currently not supported m");
	*height = 70.0 + 3 * m_aboutButton->Frame().Height() + B_LARGE_ICON
				   + 12 * (fh.ascent + fh.descent + 2 * fh.leading);
}

void PreferencesView::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("PreferencesView::MessageReceived()\n"));

	switch (message->what) {
		case DEFAULTS_REQUESTED: {
			D_MESSAGE((" -> DEFAULTS_REQUESTED\n"));

			Preferences *prefs = Preferences::getInstance();
			if (prefs) {
				prefs->setDefaults();
				char path[B_PATH_NAME_LENGTH];
				prefs->getPath(path);
				m_directoryControl->SetText(path);
				m_revertButton->SetEnabled(true);

				BDirectory dir(path);
				m_listView->setDirectory(&dir);
				Window()->PostMessage(PluginListView::FILL_PLUGIN_LIST);
			}
			break;
		}
		case REVERT_REQUESTED: {
			D_MESSAGE((" -> REVERT_REQUESTED\n"));

			Preferences *prefs = Preferences::getInstance();
			if (prefs) {
				prefs->setPath(m_initialPath.Path());
				m_directoryControl->SetText(m_initialPath.Path());
				m_revertButton->SetEnabled(false);

				BDirectory dir(m_initialPath.Path());
				m_listView->setDirectory(&dir);
				Window()->PostMessage(PluginListView::FILL_PLUGIN_LIST);
			}
			break;
		}
		case DIRECTORY_CHANGED: {
			D_MESSAGE((" -> DIRECTORY_CHANGED\n"));

			Preferences *prefs = Preferences::getInstance();
			if (prefs) {
				BTextControl *tc = dynamic_cast<BTextControl *>(FindView("Directory"));
				prefs->setPath(tc->Text());
				BDirectory dir(tc->Text());
				m_listView->setDirectory(&dir);
				m_revertButton->SetEnabled(true);
			}
			break;
		}
		case SELECT_DIRECTORY: {
			D_MESSAGE((" -> SELECT_DIRECTORY\n"));

			BTextControl *textControl = dynamic_cast<BTextControl *>(FindView("Directory"));
			BEntry entry(textControl->Text());
			entry_ref *ref = 0;
			if (entry.InitCheck() == B_OK) {
				ref = new entry_ref;
				entry.GetRef(ref);
			}
			BFilePanel *filePanel = new BFilePanel(B_OPEN_PANEL,
												   new BMessenger(this, Window()),
												   ref, B_DIRECTORY_NODE, false,
												   new BMessage(DIRECTORY_SELECTED));
			filePanel->SetButtonLabel(B_DEFAULT_BUTTON, "Select");
			filePanel->Window()->SetTitle("Select Plugin Directory");
			filePanel->Show();
			break;
		}
		case DIRECTORY_SELECTED: {
			D_MESSAGE((" -> DIRECTORY_SELECTED\n"));

			entry_ref ref;
			if (message->FindRef("refs", &ref) == B_OK) {
				BEntry entry(&ref);
				if (entry.InitCheck() != B_OK) {
					return;
				}
				BPath path(&entry);
				Preferences *prefs = Preferences::getInstance();
				if (prefs) {
					prefs->setPath(path.Path());
					BTextControl *tc = dynamic_cast<BTextControl *>(FindView("Directory"));
					tc->SetText(path.Path());
					BDirectory dir(&ref);
					m_listView->setDirectory(&dir);
					m_revertButton->SetEnabled(true);
				}
			}
			break;
		}
		case ADD_PLUGIN: {
			D_MESSAGE((" -> ADD_PLUGIN\n"));

			BFilePanel *filePanel = new BFilePanel(B_OPEN_PANEL,
												   new BMessenger(this, Window()),
												   0, B_FILE_NODE, true,
												   new BMessage(PLUGIN_ADDED));
			filePanel->SetButtonLabel(B_DEFAULT_BUTTON, "Add");
			filePanel->Window()->SetTitle("Add VST Plugin");
			filePanel->Show();
			break;
		}
		case PLUGIN_ADDED: {
			D_MESSAGE((" -> PLUGIN_ADDED\n"));

			type_code type;
			int32 count;
			if (message->GetInfo("refs", &type, &count) != B_OK) {
				return;
			}
			for (int32 i = 0; i < count; i++) {
				entry_ref ref;
				if (message->FindRef("refs", i, &ref) == B_OK) {
					m_listView->addPlugin(&ref);
				}
			}
			break;
		}
		case REMOVE_PLUGIN: {
			D_MESSAGE((" -> REMOVE_PLUGIN\n"));

			int32 index = 0, selected = 0;
			while ((selected = m_listView->CurrentSelection(index++)) >= 0) {
				PluginListItem *item = dynamic_cast<PluginListItem *>
									   (m_listView->ItemAt(selected));
				m_listView->removePlugin(item);
			}
			break;
		}
		case PluginListView::PLUGIN_COUNT_CHANGED: {
			D_MESSAGE((" -> PluginListView::PLUGIN_COUNT_CHANGED\n"));

			BRect rect(m_preferencesBox->Frame());
			rect.left += FindView("ScrollView")->Frame().right;
			rect.bottom = m_preferencesBox->ConvertToParent(m_browseButton->Frame()).top - 10.0;
			rect.InsetBy(15.0, 15.0);
			Invalidate(rect);
			break;
		}
		case PluginListView::SELECTION_CHANGED: {
			D_MESSAGE((" -> PluginListView::SELECTION_CHANGED\n"));

			int32 count;
			if (message->FindInt32("count", &count) != B_OK) {
				return;
			}
			if (count == 0) {
				m_removeButton->SetEnabled(false);
			}
			if (count == 1) {
				PluginListItem *item = dynamic_cast<PluginListItem *>
									   (m_listView->ItemAt(m_listView->CurrentSelection()));
				if (item) {
					_updateInfo(item);
				}
				m_removeButton->SetEnabled(true);
			}
			else {
				m_removeButton->SetEnabled(true);
			}
			BRect rect(m_preferencesBox->Frame());
			rect.left += FindView("ScrollView")->Frame().right;
			rect.bottom = m_preferencesBox->ConvertToParent(m_browseButton->Frame()).top - 10.0;
			rect.InsetBy(15.0, 15.0);
			Invalidate(rect);
			break;
		}
		default: {
			BView::MessageReceived(message);
		}
	}
}

// -------------------------------------------------------- //
// Internal Methods
// -------------------------------------------------------- //

void PreferencesView::_addButtons() {
	D_INTERNAL(("PreferencesView::_addButtons()\n"));

	float buttonWidth = StringWidth("mm Defaults mm");
	float width, height;

	BRect r = Bounds();
	r.InsetBy(10.0, 10.0);

	// add 'Defaults' button
	r.right = r.left + buttonWidth;
	m_defaultsButton = new BButton(r, "Defaults", "Defaults",
								   new BMessage(DEFAULTS_REQUESTED),
								   B_FOLLOW_LEFT | B_FOLLOW_BOTTOM);
	m_defaultsButton->GetPreferredSize(&width, &height);
	m_defaultsButton->ResizeTo(buttonWidth, height);
	m_defaultsButton->MoveTo(r.left, r.bottom - height);
	AddChild(m_defaultsButton);

	// add 'Revert' button
	r.left = r.right + 10.0;
	r.right = r.left + buttonWidth;
	m_revertButton = new BButton(r, "Revert", "Revert",
								 new BMessage(REVERT_REQUESTED),
								 B_FOLLOW_LEFT | B_FOLLOW_BOTTOM);
	m_revertButton->GetPreferredSize(&width, &height);
	m_revertButton->ResizeTo(buttonWidth, height);
	m_revertButton->MoveTo(r.left, r.bottom - height);
	AddChild(m_revertButton);

	// add 'About' button
	r = Bounds();
	r.InsetBy(10.0, 10.0);
	r.left = r.right - buttonWidth;
	m_aboutButton = new BButton(r, "About", "About" B_UTF8_ELLIPSIS,
								new BMessage(B_ABOUT_REQUESTED),
								B_FOLLOW_RIGHT | B_FOLLOW_BOTTOM);
	m_aboutButton->GetPreferredSize(&width, &height);
	m_aboutButton->ResizeTo(buttonWidth, height);
	m_aboutButton->MoveTo(r.left, r.bottom - height);
	AddChild(m_aboutButton);
}

void PreferencesView::_addBox() {
	D_INTERNAL(("PreferencesView::_addListBox()\n"));

	BRect r = Bounds();
	r.InsetBy(10.0, 10.0);
	r.bottom = m_aboutButton->Frame().top - 10.0;
	m_preferencesBox = new BBox(r, "Preferences Box",
						 B_FOLLOW_ALL_SIDES,
						 B_WILL_DRAW | B_FRAME_EVENTS);

	font_height fh;
	be_plain_font->GetHeight(&fh);
	float buttonWidth = StringWidth("mm Defaults mm");
	float width, height;

	// add the 'Browse' button
	r = m_preferencesBox->Bounds();
	r.InsetBy(10.0, 10.0);
	m_browseButton = new BButton(r, "Browse", "Browse" B_UTF8_ELLIPSIS,
								 new BMessage(SELECT_DIRECTORY),
								 B_FOLLOW_RIGHT | B_FOLLOW_BOTTOM);
	m_browseButton->GetPreferredSize(&width, &height);
	m_browseButton->ResizeTo(buttonWidth, height);
	m_browseButton->MoveTo(r.right - m_browseButton->Bounds().Width(),
						   r.bottom - m_browseButton->Bounds().Height());
	m_preferencesBox->AddChild(m_browseButton);

	// add the directory text-control
	r.right = m_browseButton->Frame().left - 5.0;
	m_directoryControl = new BTextControl(r, "Directory", "Plugin directory:", "",
										  new BMessage(DIRECTORY_CHANGED),
										  B_FOLLOW_LEFT_RIGHT | B_FOLLOW_BOTTOM);
	m_directoryControl->SetDivider(StringWidth("Plugin directory: "));
	m_directoryControl->MoveTo(r.left, m_browseButton->Frame().top
									   + m_browseButton->Frame().Height() / 2.0
									   - m_directoryControl->Frame().Height() / 2.0);
	m_preferencesBox->AddChild(m_directoryControl);

	// add the 'Add' button
	r = m_preferencesBox->Bounds();
	r.InsetBy(10.0, 10.0);
	r.bottom = m_browseButton->Frame().top - 20.0;
	m_addButton = new BButton(r, "Add", "Add" B_UTF8_ELLIPSIS,
							  new BMessage(ADD_PLUGIN),
							  B_FOLLOW_LEFT | B_FOLLOW_BOTTOM);
	m_addButton->ResizeToPreferred();
	m_addButton->MoveTo(r.left,
						r.bottom - m_addButton->Bounds().Height());
	m_preferencesBox->AddChild(m_addButton);

	// add the 'Remove' button
	r.OffsetTo(m_addButton->Frame().RightTop() + BPoint(10.0, 0.0));
	m_removeButton = new BButton(r, "Remove", "Remove",
								 new BMessage(REMOVE_PLUGIN),
								 B_FOLLOW_LEFT | B_FOLLOW_BOTTOM);
	m_removeButton->ResizeToPreferred();
	m_preferencesBox->AddChild(m_removeButton);

	// add the plugin list-view
	r = m_preferencesBox->Bounds();
	r.InsetBy(10.0, 10.0);
	r.left = m_addButton->Frame().left + 3.0;
	r.right = m_removeButton->Frame().right - B_V_SCROLL_BAR_WIDTH - 3.0;
	r.top += 3.0;
	r.bottom = m_removeButton->Frame().top - 8.0;
	m_listView = new PluginListView(r);
	BScrollView *scrollView = new BScrollView("ScrollView", m_listView,
											  B_FOLLOW_LEFT | B_FOLLOW_TOP_BOTTOM,
											  B_WILL_DRAW, false, true);
	m_preferencesBox->AddChild(scrollView);

	AddChild(m_preferencesBox);
}

void
PreferencesView::_drawGeneralInfo() {
	D_INTERNAL(("PreferencesView::_drawGeneralInfo()\n"));

	BRect rect(m_preferencesBox->Frame());
	rect.left += FindView("ScrollView")->Frame().right;
	rect.InsetBy(15.0, 15.0);
	font_height fh;
	GetFontHeight(&fh);
	rect.bottom = rect.top + fh.ascent + fh.leading;

	int32 installed = 0;
	int32 unsupported = 0;
	int32 selected = 0;
	for (int32 i = 0; i < m_listView->CountItems(); i++) {
		PluginListItem *item = dynamic_cast<PluginListItem *>(m_listView->ItemAt(i));
		if (item->IsSelected()) {
			selected++;
		}
		if (!item->isSupported()) {
			unsupported++;
		}
		installed++;
	}

	if (!installed) {
	}

	SetHighColor(96, 96, 96, 255);
	DrawString("Select a Plugin in the list for more ",
			   rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString("information about it.",
			   rect.LeftBottom());
	rect.bottom += 2 * (fh.ascent + fh.descent + fh.leading);
	DrawString("To install Plugins, either drop the file on",
			   rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString("the list, or press the 'Add...' button and",
			   rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString("select the Plugin file in the File Panel.",
			   rect.LeftBottom());
	rect.bottom += 2 * (fh.ascent + fh.descent + fh.leading);
	DrawString("To deinstall a Plugin, drag it out of the",
			   rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString("list to trash, or use the 'Remove' button",
			   rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString("to remove the currently selected Plugins.",
			   rect.LeftBottom());
	rect.bottom += 2 * (fh.ascent + fh.descent + fh.leading);
	SetHighColor(0, 0, 0, 255);

	BString s;
	// draw installed/unsupported plugin count
	s = "";
	s << installed << " Plugin";
	if (installed != 1) {
		s << "s";
	}
	s << " installed";
	if (unsupported > 0) {
		s << " (" << unsupported << " not supported)";
	}
	DrawString(s.String(), rect.LeftBottom());
	rect.bottom += fh.ascent + fh.descent + fh.leading;

	// count selected items
	if (selected > 0) {
		s = "";
		s << selected << " Plugins selected";
		DrawString(s.String(), rect.LeftBottom());
	}
}

void
PreferencesView::_drawPluginInfo(
	PluginListItem *item) {
	D_INTERNAL(("PreferencesView::_drawInfo()\n"));

	BString str;

	// draw icon
	BRect r = m_preferencesBox->Frame();
	r.left += FindView("ScrollView")->Frame().right;
	r.InsetBy(15.0, 15.0);
	if (m_plugInIcon) {
		SetDrawingMode(B_OP_ALPHA);
		DrawBitmapAsync(m_plugInIcon, r.LeftTop());
		SetDrawingMode(B_OP_OVER);
	}

	// draw name
	r.left += B_LARGE_ICON + 5.0;
	SetFont(be_bold_font);
	font_height fh;
	GetFontHeight(&fh);
	r.bottom = r.top + fh.ascent + fh.leading;

	DrawString(item->Text(), r.LeftBottom());
	r.bottom += fh.descent + fh.leading;
	SetFont(be_plain_font);
	GetFontHeight(&fh);

	// draw category
	r.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString(m_category.String(), r.LeftBottom());

	// draw vendor & product strings
	SetHighColor(96, 96, 96, 255);
	r.left -= B_LARGE_ICON + 5.0;
	r.bottom += 2 * (fh.ascent + fh.descent + fh.leading);
	DrawString(item->getVendor().String(), r.LeftBottom());
	r.bottom += fh.ascent + fh.descent + fh.leading;
	DrawString(item->getProduct().String(), r.LeftBottom());
	r.bottom += 2 * (fh.ascent + fh.descent + fh.leading);

	// input information
	if (item->countInputs() == 0) {
		DrawString("No input", r.LeftBottom());
	}
	else if (item->countInputs() == 1) {
		DrawString("Mono input", r.LeftBottom());
	}
	else if (item->countInputs() == 2) {
		MovePenTo(r.LeftBottom());
		DrawString("Stereo input ");
		if (item->canMono()) {
			DrawString("(accepts mono)");
		}
		else {
			DrawString("(doesn't accept mono)");
		}
	}
	else {
		str = "";
		str << item->countInputs() << " inputs";
		DrawString(str.String(), r.LeftBottom());
	}
	r.bottom += fh.ascent + fh.descent + fh.leading;

	// output information
	if (item->countOutputs() == 0) {
		DrawString("No output", r.LeftBottom());
	}
	else if (item->countOutputs() == 1) {
		DrawString("Mono output", r.LeftBottom());
	}
	else if (item->countOutputs() == 2) {
		DrawString("Stereo output", r.LeftBottom());;
	}
	else {
		str = "";
		str << item->countOutputs() << " outputs";
		DrawString(str.String(), r.LeftBottom());
	}
	r.bottom += fh.ascent + fh.descent + fh.leading;

	// parameter information
	str = "";
	str << item->countParameters() << " parameter";
	if (item->countParameters() != 1) {
		str << "s";
	}
	str << ", " << item->countPrograms() << " program";
	if (item->countPrograms() != 1) {
		str << "s";
	}
	DrawString(str.String(), r.LeftBottom());
	r.bottom += fh.ascent + fh.descent + fh.leading;

	if (!item->canRealTime()) {
		m_support = "VST Offline Mode is currently not supported";
	}

	// does the plugin bring its own interface
	if (item->hasEditor()) {
		DrawString("Uses custom editor interface", r.LeftBottom());
	}
	else {
		DrawString("Uses default user interface", r.LeftBottom());
	}
	r.bottom += fh.ascent + fh.descent + fh.leading;

	// draw support
	if (m_support.CountChars() > 0) {
		r.bottom = m_preferencesBox->ConvertToParent(m_removeButton->Frame()).top - 10.0;
		r.bottom -= fh.descent + fh.leading;
		SetHighColor(255, 0, 0, 255);
		DrawString(m_support.String(), r.LeftBottom());
	}
}

void
PreferencesView::_updateInfo(
	PluginListItem *item) {
	D_INTERNAL(("PreferencesView::_updateInfo()\n"));

	if (!item) {
		if (m_plugInIcon) {
			delete m_plugInIcon;
			m_plugInIcon = 0;
		}
	}
	else {
		if (m_plugInIcon) {
			delete m_plugInIcon;
			m_plugInIcon = 0;
		}

		BRect iconRect(0.0, 0.0, B_LARGE_ICON - 1.0, B_LARGE_ICON - 1.0);

		// create the appropriate icon and store support info
		switch (item->getCategory()) {
			case kPlugCategAnalysis: {
				m_plugInIcon = new BBitmap(iconRect, B_CMAP8);
				m_plugInIcon->SetBits(VST_EFFECT_ICON_LARGE, 1024, 0, B_CMAP8);
				m_category = "VST Analyzer";
				m_support = "VST Analyzers are currently not supported";
				break;
			}
			case kPlugCategSynth: {
				m_plugInIcon = new BBitmap(iconRect, B_CMAP8);
				m_plugInIcon->SetBits(VST_SYNTH_ICON_LARGE, 1024, 0, B_CMAP8);
				m_category = "VST Instrument";
				m_support = "";
				break;
			}
			default: {
				m_plugInIcon = new BBitmap(iconRect, B_CMAP8);
				m_plugInIcon->SetBits(VST_EFFECT_ICON_LARGE, 1024, 0, B_CMAP8);
				m_category = "VST Effect";
				m_support = "";
				break;
			}
		}
	}

	BRect updateRect = m_preferencesBox->Frame();
	updateRect.left += FindView("ScrollView")->Frame().right;
	updateRect.bottom -= updateRect.bottom - m_browseButton->Frame().top;
	updateRect.InsetBy(15.0, 15.0);
	Invalidate(updateRect);
}

// END -- PreferencesView.cpp --
