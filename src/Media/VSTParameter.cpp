// VSTParameter.cpp

#include "VSTParameter.h"
#include "VSTPlugin.h"
#include "VSTDefs.h"
#include "StringUtils.h"

// VST2 SDK
#include "aeffectx.h"

#include <Debug.h>
#define D_ALLOC(x) //PRINT (x)
#define D_PARAMETER(x) //PRINT (x)

// -------------------------------------------------------- //
// + Constructor/Destructor
// -------------------------------------------------------- //

VSTParameter::VSTParameter(
	AEffect *effect,
	int32 parameterID)
	: m_effect(effect),
	  m_parameterID(parameterID),
	  m_kind(CONTINUOUS),
	  m_minValue(0.0),
	  m_maxValue(1.0),
	  m_stepSize(0.005) {
	D_ALLOC(("VSTParameter::VSTParameter(%ld)\n", m_parameterID));

	// fetch parameter name
	char name[32];
	m_effect->dispatcher(m_effect, effGetParamName, m_parameterID,
						 0, name, 0.0);
	m_name = name;
	if (m_name.CountChars() > 0) {
		trim_string(m_name);
	}
	else {
		m_name = "Untitled Parameter ";
		m_name << m_parameterID;
	}

	// if the plugin supports VstParameterProperties, will use
	// that info
	VstParameterProperties properties;
	if (m_effect->dispatcher(m_effect, effGetParameterProperties,
							 m_parameterID, 0, &properties, 0.0)) {
		D_ALLOC((" -> plugin supports VstParameterProperties\n"));
		if (properties.flags & kVstParameterUsesFloatStep) {
			D_ALLOC((" -> parameter uses float step\n"));
			m_stepSize = properties.stepFloat;
			return;
		}
		if (properties.flags & kVstParameterIsSwitch) {
			D_ALLOC((" -> parameter is switch\n"));
			m_kind = DISCRETE;
		}
		if (properties.flags & kVstParameterUsesIntegerMinMax) {
			D_ALLOC((" -> parameter uses min/max integer\n"));
			m_minValue = static_cast<float>(properties.minInteger);
			m_maxValue = static_cast<float>(properties.maxInteger);
			D_ALLOC((" -> min value = %f, max value = %f\n", m_minValue, m_maxValue));
			m_stepSize = 1.0f;
		}
		if (properties.flags & kVstParameterUsesIntStep) {
			D_ALLOC((" -> parameter uses integer step\n"));
			m_stepSize = static_cast<float>(properties.stepInteger);
		}
	}

	// fetch parameter unit
	if ((m_minValue != 0.0f) || (m_maxValue != 1.0f)) {
		char unit[32];
		m_effect->dispatcher(m_effect, effGetParamLabel, m_parameterID,
							 0, unit, 0.0);
		m_unit = unit;
		if (m_unit.CountChars() > 0) {
			trim_string(m_unit);
		}
	}
}

VSTParameter::~VSTParameter() {
	D_ALLOC(("VSTParameter::~VSTParameter(%ld)\n", m_parameterID));

}

// -------------------------------------------------------- //
// + Operations
// -------------------------------------------------------- //

void VSTParameter::createParameter(
	BParameterGroup *inGroup) {
	D_PARAMETER(("VSTParameter::createParameter()\n"));

	if (m_kind == CONTINUOUS) {
		BContinuousParameter *cp;
		cp = inGroup->MakeContinuousParameter(m_parameterID, B_MEDIA_NO_TYPE,
											  m_name.String(), B_GENERIC,
											  m_unit.String(),
											  m_minValue, m_maxValue, m_stepSize);
	}
	else {
		BDiscreteParameter *dp;
		dp = inGroup->MakeDiscreteParameter(m_parameterID, B_MEDIA_NO_TYPE,
											m_name.String(), B_GENERIC);
		if (dp) {
			D_PARAMETER((" -> discrete parameter:\n"));
			// fill parameter with the switch items
			int32 step = 0;
			int32 value = static_cast<int32>(m_minValue);
			float initialValue = m_effect->getParameter(m_effect, m_parameterID);
			while (value <= static_cast<int32>(m_maxValue)) {
				D_ALLOC((" -> setting value %ld\n", value));
				setValue(value - static_cast<int32>(m_minValue));
				char item[32];
				m_effect->dispatcher(m_effect, effGetParamDisplay, m_parameterID,
									 0, item, 0.0);
				BString itemString = item;
				trim_string(itemString);
				D_PARAMETER((" -> adding (%ld, '%s')\n", step, itemString.String()));
				dp->AddItem(step, itemString.String());
				value += static_cast<int32>(m_stepSize);
				step++;
			}
			m_effect->setParameter(m_effect, m_parameterID, initialValue);
		}
	}
}

bool VSTParameter::getValue(
	int32 *value) {
	D_PARAMETER(("VSTParameter::getValue(discrete)\n"));

	if (m_kind == DISCRETE) {
		float fValue = m_effect->getParameter(m_effect, m_parameterID);
		*value = static_cast<int32>((m_maxValue - m_minValue) * fValue);
		*value += static_cast<int32>(m_minValue);
		return true;
	}
	return false;
}

float VSTParameter::setValue(
	int32 value) {
	D_PARAMETER(("VSTParameter::setValue(%ld)\n", value));

	if (m_kind == DISCRETE) {
		float fValue = static_cast<float>(value);
		fValue = fValue / (m_maxValue - m_minValue);
		D_PARAMETER((" -> converted to %f\n", fValue));
		m_effect->setParameter(m_effect, m_parameterID, fValue);
		return fValue;
	}
	return -1.0;
}

bool VSTParameter::getValue(
	float *value) {
	D_PARAMETER(("VSTParameter::getValue(continuous)\n"));

	if (m_kind == CONTINUOUS) {
		*value = m_effect->getParameter(m_effect, m_parameterID);
		*value *= m_maxValue - m_minValue;
		*value += m_minValue;
		return true;
	}
	return false;
}

float VSTParameter::setValue(
	float value) {
	D_PARAMETER(("VSTParameter::setValue(%f)\n", value));

	if (m_kind == CONTINUOUS) {
		value = (value - m_minValue) / (m_maxValue - m_minValue);
		m_effect->setParameter(m_effect, m_parameterID, value);
		return value;
	}
	return -1.0;
}

// END -- VSTParameter.cpp --
