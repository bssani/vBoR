#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"
#include "P5dTestFixture.h"
#include "R17TestFixture.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "Interaction/IsdkGrabbableComponent.h"

namespace
{
	struct FR17World
	{
		UWorld* World = UWorld::CreateWorld(EWorldType::Game, false);

		AR17PhysicalWheel* SpawnWheel(bool bFollowPhysicalWheel)
		{
			auto* Wheel = World->SpawnActor<AR17PhysicalWheel>();
			if (bFollowPhysicalWheel)
			{
				Wheel->bFollowPhysicalWheel = true;
			}
			World->InitializeActorsForPlay(FURL());
			World->GetWorldSettings()->NotifyBeginPlay();
			return Wheel;
		}

		~FR17World()
		{
			World->EndPlay(EEndPlayReason::Quit);
			World->DestroyWorld(false);
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FR17Defaults, "vBoR.R17.E1HandGrabDefaults",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FR17Defaults::RunTest(const FString&)
{
	FR17World Fixture;
	auto* Wheel = Fixture.SpawnWheel(false);
	TestFalse(TEXT("Physical input off by default"), Wheel->bFollowPhysicalWheel);
	TestEqual(TEXT("Default raw input axis"), Wheel->PhysicalWheelAxis.GetFName(), FName(TEXT("GenericUSBController_Axis1")));
	TestEqual(TEXT("Default axis value at limit"), Wheel->PhysicalAxisAtLimit, 0.5f);
	TestTrue(TEXT("Palm grab enabled by default"), Wheel->Grabbable->IsGrabInputMethodAllowed(EIsdkGrabInputMethod::Palm));
	Wheel->AxisValue = 0.25f;
	Wheel->Tick(0.01f);
	TestEqual(TEXT("Hand mode ignores physical input"), Wheel->GetAngleDeg(), 0.f);
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FR17Angles, "vBoR.R17.E2PhysicalAxisAngles",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FR17Angles::RunTest(const FString&)
{
	FR17World Fixture;
	auto* Wheel = Fixture.SpawnWheel(true);
	TestFalse(TEXT("Palm grab disabled in physical mode"), Wheel->Grabbable->IsGrabInputMethodAllowed(EIsdkGrabInputMethod::Palm));
	Wheel->AxisValue = 0.25f;
	Wheel->Tick(0.01f);
	TestEqual(TEXT("Quarter-axis value gives half of the 450 deg limit"), Wheel->GetAngleDeg(), 225.f);
	TestTrue(TEXT("Positive angle rotates the visual pivot clockwise"),
		Wheel->AxisPivot->GetRelativeRotation().Quaternion().Equals(FQuat(FVector::XAxisVector, FMath::DegreesToRadians(-225.0)), 0.001));
	Wheel->AxisValue = -0.5f;
	Wheel->Tick(0.01f);
	TestEqual(TEXT("Negative limit"), Wheel->GetAngleDeg(), -450.f);
	Wheel->AxisValue = 0.8f;
	Wheel->Tick(0.01f);
	TestEqual(TEXT("Beyond positive limit clamps"), Wheel->GetAngleDeg(), 450.f);
	TestNull(TEXT("Hand interaction overlay absent"), Wheel->WheelMesh->GetOverlayMaterial());
	return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FR17Limit, "vBoR.R17.E3LimitEventAndReadFailure",
	EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)
bool FR17Limit::RunTest(const FString&)
{
	FR17World Fixture;
	auto* Wheel = Fixture.SpawnWheel(true);
	auto* Observer = NewObject<UP5dLimitObserver>(Wheel);
	Wheel->OnLimitReached.AddDynamic(Observer, &UP5dLimitObserver::Reached);

	Wheel->Tick(0.01f);
	TestTrue(TEXT("No limit event at center"), Observer->Directions.IsEmpty());
	Wheel->AxisValue = 0.5f;
	Wheel->Tick(0.01f);
	TestTrue(TEXT("Positive limit fires once"), Observer->Directions == TArray<int32>{1});
	Wheel->Tick(0.01f);
	TestTrue(TEXT("Holding at limit does not repeat event"), Observer->Directions == TArray<int32>{1});
	Wheel->AxisValue = 0.f;
	Wheel->bAxisReadable = false;
	Wheel->Tick(0.01f);
	TestEqual(TEXT("Failed read keeps last angle"), Wheel->GetAngleDeg(), 450.f);
	TestTrue(TEXT("Failed read does not repeat event"), Observer->Directions == TArray<int32>{1});
	return true;
}
#endif
