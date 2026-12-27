// PluginListView.cpp

#include "PluginListView.h"
#include "PluginListItem.h"
#include "Preferences.h"
#include "VSTUtils.h"

// Interface Kit
#include <Alert.h>
#include <TextControl.h>
#include <Window.h>
// Storage Kit
#include <Entry.h>
#include <FindDirectory.h>
#include <NodeMonitor.h>
#include <Path.h>
#include <Volume.h>
// Support Kit
#include <String.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_MESSAGE(x) //PRINT(x)
#define D_OPERATION(x) //PRINT(x)
#define D_INTERNAL(x) //PRINT(x)

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

PluginListView::PluginListView(
	BRect frame)
	: BListView(frame, "PluginListView",
				B_MULTIPLE_SELECTION_LIST,
				B_FOLLOW_LEFT | B_FOLLOW_TOP_BOTTOM),
	  m_defocusWhenDone(false),
	  m_inactivateWhenDone(false) {
	D_ALLOC(("PluginListView::PluginListView()\n"));

}

PluginListView::~PluginListView() {
	D_ALLOC(("PluginListView::~PluginListView()\n"));

	setDirectory(0);
}

// -------------------------------------------------------- //
// BListView Implementation
// -------------------------------------------------------- //

bool
PluginListView::InitiateDrag(
	BPoint point,
	int32 index,
	bool wasSelected) {
	D_HOOK(("PluginListView::InitiateDrag()\n"));

	if (wasSelected) {
		BMessage message(B_SIMPLE_DATA);
		BRect rect = ItemFrame(index);
		int32 selected = 0, index = 0;
		while ((selected = CurrentSelection(index++)) >= 0) {
			BPath path = dynamic_cast<PluginListItem *>(ItemAt(selected))->getPath();
			BEntry entry(path.Path(), false);
			entry_ref ref;
			entry.GetRef(&ref);
			message.AddRef("refs", &ref);
			if (Bounds().Contains(ItemFrame(selected))) {
				rect = rect | ItemFrame(selected);
			}
		}
		DragMessage(&message, rect);
		return true;
	}
	return false;
}

void
PluginListView::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("PluginListView::MessageReceived()\n"));

	switch (message->what) {
		case FILL_PLUGIN_LIST: {
			D_MESSAGE((" -> FILL_PLUGIN_LIST\n"));

			int32 plugID = 0;
			if (message->FindInt32("plug_id", &plugID) != B_OK) {
				message->AddInt32("plug_id", 0);
			}
			if (findNextPlugin(plugID) == B_OK) {
				message->ReplaceInt32("plug_id", plugID + 1);
				Window()->PostMessage(message, this);
			}
			break;
		}
		case B_SIMPLE_DATA: {
			D_MESSAGE((" -> B_SIMPLE_DATA\n"));

			int32 count;
			type_code type;
			if ((message->GetInfo("refs", &type, &count) != B_OK)
			 || (count == 0)) {
				return;
			}
			for (int32 i = 0; i < count; i++) {
				entry_ref ref;
				if (message->FindRef("refs", i, &ref) != B_OK) {
					return;
				}
				addPlugin(&ref);
			}
			Invalidate();
			break;
		}
		case B_NODE_MONITOR: {
			D_MESSAGE((" -> B_NODE_MONITOR"));

			int32 opcode;
			if (message->FindInt32("opcode", &opcode) != B_OK) {
				return;
			}
			switch (opcode) {
				case B_ENTRY_CREATED: {
					D_MESSAGE((" -> opcode: B_ENTRY_CREATED\n"));

					entry_ref ref;
					const char *name;
					message->FindInt32("device", &ref.device);
					message->FindInt64("directory", &ref.directory);
					message->FindString("name", &name);
					ref.set_name(name);
					BEntry entry(&ref);
					if (entry.InitCheck() != B_OK) {
						D_OPERATION((" -> '%s' is not a valid entry\n", ref.name));
						return;
					}
					// check if the file really is a plugin
					BPath path(&entry);
					if (!VSTUtils::isVSTPlugin(path.Path())) {
						return;
					}
					_addPluginItem(&path);
					break;
				}
				case B_ENTRY_REMOVED: {
					D_MESSAGE((" -> opcode: B_ENTRY_REMOVED\n"));

					ino_t inode;
					message->FindInt64("node", &inode);
					// find the corresponding PluginListItem
					PluginListItem *item;
					for (int32 i = 0; i < CountItems(); i++) {
						item = dynamic_cast<PluginListItem *>(ItemAt(i));
						if (item && (item->inode == inode)) {
							_removePluginItem(item);
						}
					}
					break;
				}
				case B_ENTRY_MOVED: {
					D_MESSAGE((" -> opcode: B_ENTRY_MOVED\n"));

					entry_ref ref;
					const char *name;
					message->FindInt32("device", &ref.device);
					message->FindInt64("to directory", &ref.directory);
					message->FindString("name", &name);
					ref.set_name(name);
					BEntry entry(&ref);
					if (entry.InitCheck() != B_OK) {
						D_MESSAGE((" -> not a valid entry!\n"));
						return;
					}
					BPath path(&entry);
					if (path.GetParent(&path) != B_OK) {
						D_MESSAGE((" -> couldn't get parent path\n"));
						return;
					}
					BPath plugInPath(&m_directory, "");
					if (path != plugInPath) {
						// plugin moved out of directory
						D_MESSAGE((" -> plugin moved out of directory\n"));
						ino_t inode;
						if (message->FindInt64("node", &inode) == B_OK) {
							PluginListItem *item;
							for (int32 i = 0; i < CountItems(); i++) {
								item = dynamic_cast<PluginListItem *>(ItemAt(i));
								if (item && (item->inode == inode)) {
									_removePluginItem(item);
								}
							}
						}
					}
					else {
						// plugin moved into directory
						D_MESSAGE((" -> plugin moved into directory\n"));
						BEntry entry(&ref);
						if (entry.InitCheck() != B_OK) {
							D_OPERATION((" -> '%s' is not a valid entry\n", ref.name));
							return;
						}
						// check if the file really is a plugin
						BPath path(&entry);
						if (!VSTUtils::isVSTPlugin(path.Path())) {
							return;
						}
						_addPluginItem(&path);
					}
					break;
				}
			}
			break;
		}
		default: {
			BListView::MessageReceived(message);
		}
	}
}

void
PluginListView::MouseMoved(
	BPoint point,
	uint32 transit,
	const BMessage *message) {
	D_HOOK(("PluginListView::MouseMoved()\n"));

	if (message && (message->what == B_SIMPLE_DATA)) {
		switch (transit) {
			case B_ENTERED_VIEW: {
				int32 count;
				type_code type;
				if ((message->GetInfo("refs", &type, &count) != B_OK)
				 || (count == 0)) {
					return;
				}
				for (int32 i = 0; i < count; i++) {
					entry_ref ref;
					if (message->FindRef("refs", i, &ref) != B_OK) {
						return;
					}
					BEntry entry(&ref);
					if (entry.InitCheck() != B_OK) {
						return;
					}
					BPath path(&entry);
					if (VSTUtils::isVSTPlugin(path.Path())) {
						if (!Window()->IsActive()) {
							Window()->Activate(true);
							m_inactivateWhenDone = true;
						}
						if (!IsFocus()) {
							MakeFocus(true);
							m_defocusWhenDone = true;
						}
						return;
					}
				}
				break;
			}
			case B_EXITED_VIEW: {
				if (m_defocusWhenDone) {
					MakeFocus(false);
					m_defocusWhenDone = false;
				}
				if (m_inactivateWhenDone) {
					Window()->Activate(false);
					m_inactivateWhenDone = false;
				}
				break;
			}
		}
		return;
	}

	BListView::MouseMoved(point, transit, message);
}

void
PluginListView::SelectionChanged() {
	D_HOOK(("PluginListView::SelectionChanged()\n"));

	int32 index = 0, selected = 0, count = 0;
	while ((selected = CurrentSelection(index++)) >= 0) {
		count++;
	}

	BMessage message(SELECTION_CHANGED);
	message.AddInt32("count", count);
	Window()->PostMessage(&message, Parent());
}

// -------------------------------------------------------- //
// Operations
// -------------------------------------------------------- //

void
PluginListView::addPlugin(
	entry_ref *ref) {
	D_OPERATION(("PluginListView::addPlugin()\n"));

	// check if the entry is valid
	BEntry entry(ref);
	if (entry.InitCheck() != B_OK) {
		D_OPERATION((" -> '%s' is not a valid entry\n", ref->name));
		return;
	}

	// check if the file really is a plugin
	BPath path(&entry);
	if (!VSTUtils::isVSTPlugin(path.Path())) {
		BString alertText;
		alertText << "'" << path.Leaf() << "'" << "is not a VST Plugin";
		BAlert *alert = new BAlert("Add VST Plugin", alertText.String(),
								   "Too bad", 0, 0, B_WIDTH_AS_USUAL,
								   B_STOP_ALERT);
		alert->Go(0);
		return;
	}

	if (m_directory.InitCheck() != B_OK) {
		D_OPERATION((" -> get plugins directory first\n"));
		// acquire directory from the settings file
		Preferences *prefs = Preferences::getInstance();
		if (prefs) {
			char path[B_PATH_NAME_LENGTH];
			prefs->getPath(path);
			BDirectory dir(path);
			if (dir.InitCheck() != B_OK) {
				BPath pluginPath(path), parent;
				if (pluginPath.GetParent(&parent) != B_OK) {
					BString alertText;
					alertText << "'" << path << "' not a valid path.";
					BAlert *alert = new BAlert("Add VST Plugin", alertText.String(),
											   "Too bad", 0, 0, B_WIDTH_AS_USUAL,
											   B_STOP_ALERT);
					alert->Go(0);
					return;
				}
				D_OPERATION((" -> will create directory in %s\n", parent.Path()));
				BDirectory parentDir(parent.Path());
				if ((parentDir.InitCheck() != B_OK)
				 || (parentDir.CreateDirectory(pluginPath.Leaf(), &dir) != B_OK)) {
					BString alertText;
					alertText << "'" << path << "' is not a valid path.";
					BAlert *alert = new BAlert("Add VST Plugin", alertText.String(),
											   "Too bad", 0, 0, B_WIDTH_AS_USUAL,
											   B_STOP_ALERT);
					alert->Go(0);
					return;
				}
			}
			setDirectory(&dir, false);
		}
		else {
			return;
		}
	}

	status_t error = entry.MoveTo(&m_directory);
	if (error) {
		BString alertText;
		alertText << "Could not add plugin (" << strerror(error) << ").";
		BAlert *alert = new BAlert("Add VST Plugin", alertText.String(),
								   "Too bad", 0, 0, B_WIDTH_AS_USUAL,
								   B_STOP_ALERT);
		alert->Go(0);
		return;
	}
	// actually adding the item to the list will be done through the
	// NodeMonitor notification
}

void
PluginListView::removePlugin(
	PluginListItem *item) {
	D_OPERATION(("PluginListView::removePlugin()\n"));

	BPath path = item->getPath();
	if (path.InitCheck() != B_OK) {
		return;
	}

	entry_ref ref;
	BEntry entry(path.Path());
	entry.GetRef(&ref);
	if (entry.InitCheck() != B_OK) {
		return;
	}

	BVolume volume(ref.device);
	BPath trash;
	if (find_directory(B_TRASH_DIRECTORY, &trash, false, &volume) != B_OK) {
		return;
	}

	BDirectory dir(trash.Path());
	entry.MoveTo(&dir);

	// actually removing the item from the list will be done through the
	// NodeMonitor notification
}

status_t
PluginListView::findNextPlugin(
	int32 plugID) {
	D_OPERATION(("PluginListView::findNextPlugin(%ld)\n",
				 plugID));

	status_t error = B_ERROR;
	while (error) {
		BEntry entry;
		error = m_directory.GetNextEntry(&entry, true);
		if (error) {
			D_OPERATION((" -> couldn't get next entry (%s)\n",
						 strerror(error)));
			return error;
		}

		BPath path(&entry);
		_addPluginItem(&path);
	}

	return B_OK;
}

void
PluginListView::setDirectory(
	const BDirectory *dir,
	bool fill) {
	D_OPERATION(("PluginListView::setDirectory()\n"));

	if (CountItems() > 0) {
		PluginListItem *item = dynamic_cast<PluginListItem *>(FirstItem());
		while (item) {
			RemoveItem(item);
			delete item;
			item = dynamic_cast<PluginListItem *>(FirstItem());
		}
	}

	if (m_directory.InitCheck() == B_OK) {
		stop_watching(BMessenger(this));
	}

	if (!dir) {
		return;
	}

	m_directory = *dir;
	m_directory.Rewind();
	node_ref ref;
	if (m_directory.GetNodeRef(&ref) == B_OK) {
		watch_node(&ref, B_WATCH_DIRECTORY, BMessenger(this, Window()));
	}
	if (fill) {
		Window()->PostMessage(FILL_PLUGIN_LIST, this);
	}
}

// -------------------------------------------------------- //
// Internal Operations
// -------------------------------------------------------- //

bool
PluginListView::_addPluginItem(
	const BPath *path) {
	D_INTERNAL(("PluginListView::_addPluginItem(%s)\n",
				path->Path()));

	bool retVal = false;
	AEffect *effect = 0;
	vst_plugin_ref ref;
	ref.path = *path;
	ref.image = 0;
	if (VSTUtils::loadVSTPlugin(&ref, &effect) == B_OK) {
		retVal = AddItem(new PluginListItem(VSTUtils::makeNameFor(path->Path(), effect),
											effect, *path));
		status_t error = unload_add_on(ref.image);
		if (error) {
			D_OPERATION(("### COULD NOT UNLOAD ADD-ON! (%s) ###\n",
						 strerror(error)));
		}
		SortItems(compareText);

		// tell the window to update
		BMessage message(PLUGIN_COUNT_CHANGED);
		message.AddInt32("count", CountItems());
		Window()->PostMessage(&message, Parent());

		return true;
	}

	return false;
}

bool
PluginListView::_removePluginItem(
	PluginListItem *item) {
	D_INTERNAL(("PluginListView::_removePluginListItem()\n"));

	if (RemoveItem(item)) {
		delete item;
		SortItems(compareText);

		// tell the window to update
		BMessage message(PLUGIN_COUNT_CHANGED);
		message.AddInt32("count", CountItems());
		Window()->PostMessage(&message, Parent());

		return true;
	}

	return false;
}

// END -- PluginListView.cpp --
