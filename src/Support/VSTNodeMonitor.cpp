// VSTNodeMonitor.cpp

#include "VSTNodeMonitor.h"
#include "VSTAddOn.h"

// Application Kit
#include <Messenger.h>
// Storage Kit
#include <Entry.h>
#include <Node.h>
#include <NodeMonitor.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)		// Constructor/Destructor
#define D_HOOK(x) //PRINT(x)		// BLooper Implementation
#define D_MESSAGE(x) //PRINT(x)		// MessageReceived()

// -------------------------------------------------------- //
// Constructor/Destructor
// -------------------------------------------------------- //

VSTNodeMonitor::VSTNodeMonitor(
	const char *path,
	VSTAddOn *addOn)
	: BLooper("VST NodeMonitor", B_LOW_PRIORITY),
	  m_path(path),
	  m_addOn(addOn) {
	D_ALLOC(("VSTNodeMonitor::VSTNodeMonitor()\n"));

	node_ref ref;
	BNode node(path);
	if ((node.InitCheck() == B_OK)
	 && (node.GetNodeRef(&ref) == B_OK)) {
		Run();
		watch_node(&ref, B_WATCH_DIRECTORY, BMessenger(this));
	}
}

// -------------------------------------------------------- //
// BLooper Implementation
// -------------------------------------------------------- //

void VSTNodeMonitor::MessageReceived(
	BMessage *message) {
	D_MESSAGE(("VSTNodeMonitor::MessageReceived()\n"));

	switch (message->what) {
		case B_NODE_MONITOR: {
			D_MESSAGE((" -> B_NODE_MONITOR\n"));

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
						D_MESSAGE((" -> not a valid entry!\n"));
						return;
					}
					// try to add it
					m_addOn->addPlugin(&entry, true);
					break;
				}
				case B_ENTRY_REMOVED: {
					D_MESSAGE((" -> opcode: B_ENTRY_REMOVED\n"));

					ino_t inode;
					message->FindInt64("node", &inode);
					// try to remove it
					m_addOn->removePlugin(inode, true);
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
					if (path != m_path) {
						// plugin moved out of directory
						D_MESSAGE((" -> plugin moved out of directory\n"));
						ino_t inode;
						if (message->FindInt64("node", &inode) == B_OK) {
							m_addOn->removePlugin(inode, true);
						}
					}
					else {
						// plugin moved into directory
						D_MESSAGE((" -> plugin moved into directory\n"));
						m_addOn->addPlugin(&entry, true);
					}
					break;
				}
			}
			break;
		}
		default: {
			BLooper::MessageReceived(message);
		}
	}
}

bool VSTNodeMonitor::QuitRequested() {
	D_HOOK(("VSTNodeMonitor::QuitRequested()\n"));

	m_addOn = 0;
	stop_watching(BMessenger(this));

	return true;
}

// END -- VSTNodeMonitor.cpp --
