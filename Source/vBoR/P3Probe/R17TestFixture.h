#pragma once

#include "../Interaction/VBoRSteeringWheel.h"
#include "R17TestFixture.generated.h"

UCLASS()
class AR17PhysicalWheel : public AVBoRSteeringWheel
{
	GENERATED_BODY()
public:
	float AxisValue = 0.f;
	bool bAxisReadable = true;

protected:
	virtual bool ReadPhysicalAxis(float& Value) const override
	{
		Value = AxisValue;
		return bAxisReadable;
	}
};
