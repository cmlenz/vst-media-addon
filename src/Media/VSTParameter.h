// VSTParameter.h
//
// * PURPOSE
//	 Wrapper class for VST parameters
//
// * HISTORY
//   c.lenz		17jan99		Begun
//

#ifndef __VSTParameter_H__
#define __VSTParameter_H__

// Media Kit
#include <ParameterWeb.h>
// Support Kit
#include <String.h>

class AEffect;

class VSTParameter {

	friend class VSTPlugin;

public:						// Constants

	enum host_parameter {
							BYPASS = 0,
							MUTE,

							MAX_HOST_PARAMETER
	};

	enum kind_t {
							CONTINUOUS,
							DISCRETE
	};

public:						// Ctor/Dtor

							VSTParameter(
								AEffect *effect,
								int32 parameterID);

							~VSTParameter();

public:						// Accessors

	bool					isContinuous()
							{ return (m_kind == CONTINUOUS); }

	bool					isDiscrete()
							{ return (m_kind == DISCRETE); }

public:						// Operations

	// get/set for discrete parameters; will translate from
	// 0.0-1.0 float interpretation
	bool					getValue(
								int32 *value);
	// returns the vst representation of the parameters
	// (ie float 0.0 - 1.0); values < 0.0 tell you the
	// parameter doesn't exist
	float					setValue(
								int32 value);

	// get/set for continuous parameters
	bool					getValue(
								float *value);
	// returns the vst representation of the parameters
	// (ie float 0.0 - 1.0); values < 0.0 tell you the
	// parameter doesn't exist
	float					setValue(
								float value);

	// creates either a BContinuousParameter or a BDiscreteParameter
	// in the given BParameterGroup
	void					createParameter(
								BParameterGroup *inGroup);

private:					// data members

	AEffect				   *m_effect;

	int32					m_parameterID;

	BString					m_name;
	BString					m_unit;
	int32					m_kind;

	float					m_minValue;
	float					m_maxValue;
	float					m_stepSize;
};

#endif /*__VSTParameter_H__*/
