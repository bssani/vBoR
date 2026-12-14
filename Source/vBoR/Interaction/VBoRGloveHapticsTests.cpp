#include "VBoRGloveHaptics.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FVBoRGloveContactPulseTest, "vBoR.Interaction.GloveHaptics.ContactPulse", EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FVBoRGloveContactPulseTest::RunTest(const FString& Parameters)
{
	FVBoRGloveContactPulse Pulse;
	TestFalse(TEXT("First tracked frame inside geometry does not pulse"), Pulse.Update(true, true, 0.0, 0.15));
	TestFalse(TEXT("Staying in contact does not pulse"), Pulse.Update(true, true, 0.1, 0.15));
	TestFalse(TEXT("Leaving does not pulse"), Pulse.Update(true, false, 0.2, 0.15));
	TestTrue(TEXT("Entering pulses"), Pulse.Update(true, true, 0.3, 0.15));
	TestFalse(TEXT("Leave"), Pulse.Update(true, false, 0.35, 0.15));
	TestFalse(TEXT("Re-enter inside cooldown does not pulse (jitter)"), Pulse.Update(true, true, 0.4, 0.15));
	TestFalse(TEXT("Leave again"), Pulse.Update(true, false, 0.5, 0.15));
	TestTrue(TEXT("Re-enter after cooldown pulses"), Pulse.Update(true, true, 0.6, 0.15));

	// Tracking loss is hold, not contact: recovery inside geometry does not pulse
	TestFalse(TEXT("Lost frame"), Pulse.Update(false, false, 0.7, 0.15));
	TestFalse(TEXT("Recover inside geometry does not pulse"), Pulse.Update(true, true, 1.0, 0.15));
	TestFalse(TEXT("Lost again"), Pulse.Update(false, false, 1.1, 0.15));
	TestFalse(TEXT("Recover outside"), Pulse.Update(true, false, 1.2, 0.15));
	TestTrue(TEXT("Then entering pulses"), Pulse.Update(true, true, 1.3, 0.15));
	return true;
}
#endif
