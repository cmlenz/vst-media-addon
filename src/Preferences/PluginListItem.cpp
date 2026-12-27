// PluginListItem.cpp

#include "PluginListItem.h"
#include "VSTDefs.h"
// VST SDK
#include "aeffectx.h"

// Interface Kit
#include <View.h>
// Storage Kit
#include <Entry.h>

#include <Debug.h>
#define D_ALLOC(x) //PRINT(x)
#define D_HOOK(x) //PRINT(x)
#define D_FRIEND(x) //PRINT(x)

// -------------------------------------------------------- //
// Ctor/Dtor
// -------------------------------------------------------- //

PluginListItem::PluginListItem(
	const char *name,
	AEffect *effect,
	BPath path,
	int level,
	bool expanded)
	: BStringItem(name, level, expanded),
	  m_path(path),
	  m_canMono(false),
	  m_canRealTime(true),
	  m_hasEditor(false),
	  m_supported(true) {
	D_ALLOC(("PluginListItem::PluginListItem()\n"));

	BEntry entry(path.Path(), true);
	struct stat st;
	entry.GetStat(&st);
	inode = st.st_ino;

	// acquire vendor
	char vendor[VSTDefs::VST_VENDOR_STRING_LENGTH];
	if (effect->dispatcher(effect, effGetVendorString, 0, 0,
						   reinterpret_cast<void *>(vendor), 0.0)) {
		m_vendor = vendor;
	}
	else {
		m_vendor = "";
	}

	// acquire product
	char product[VSTDefs::VST_PRODUCT_STRING_LENGTH];
	if (effect->dispatcher(effect, effGetProductString, 0, 0,
						   reinterpret_cast<void *>(product), 0.0)) {
		m_product = product;
	}
	else {
		m_product = "";
	}

	// acquire category
	m_category = effect->dispatcher(effect, effGetPlugCategory,
									0, 0, 0, 0.0);
	m_numInputs = effect->numInputs;
	m_numOutputs = effect->numOutputs;
	m_numParams = effect->numParams;
	m_numPrograms = effect->numPrograms;

	// interpret flags
	if (effect->flags & effFlagsCanMono) {
		m_canMono = true;
	}
	if (effect->flags & effFlagsHasEditor) {
		m_hasEditor = true;
	}

	// interpret canDo's
	char what[] = "noRealTime";
	if (effect->dispatcher(effect, effCanDo, 0, 0,
						   reinterpret_cast<void *>(what), 0.0) > 0) {
		m_canRealTime = false;
	}

	if (getCategory() == kPlugCategAnalysis) {
		// we don't currently support analysis plugs
		m_supported = false;
	}
	if (!canRealTime()) {
		m_supported = false;
	}

	// delete effect
	effect->dispatcher(effect, effClose, 0, 0, 0, 0.0);
}

PluginListItem::~PluginListItem() {
	D_ALLOC(("PluginListItem::~PluginListItem()\n"));

}

// -------------------------------------------------------- //
// BStringItem Implementation
// -------------------------------------------------------- //

void
PluginListItem::DrawItem(
	BView *owner,
	BRect frame,
	bool complete) {
	D_HOOK(("PluginListItem::DrawItem()\n"));

	if (!m_supported) {
		if (!IsSelected()) {
			owner->SetHighColor(144, 144, 144, 255);
		}
		else {
			owner->SetHighColor(96, 96, 96, 255);
		}
	}
	else {
		owner->SetHighColor(0, 0, 0, 255);
	}
	BStringItem::DrawItem(owner, frame, complete);
}

// -------------------------------------------------------- //
// Friend Functions
// -------------------------------------------------------- //

int
compareText(
	const void *lValue,
	const void *rValue) {
	D_FRIEND(("compareText()\n"));

	const PluginListItem *lItem = *(reinterpret_cast<const PluginListItem* const*>
									(reinterpret_cast<const void* const*>(lValue)));
	const PluginListItem *rItem = *(reinterpret_cast<const PluginListItem* const*>
									(reinterpret_cast<const void* const*>(rValue)));
	int returnValue = 0;
	BString lString = lItem->Text();
	lString.ToUpper();
	BString rString = rItem->Text();
	rString.ToUpper();
	if (lString < rString)
	{
		returnValue = -1;
	}
	else if (lString > rString)
	{
		returnValue = 1;
	}
	return returnValue;
}

// END -- PluginListItem.cpp --
