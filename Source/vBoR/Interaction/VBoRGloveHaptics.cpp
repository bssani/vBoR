#include "VBoRGloveHaptics.h"

#include "BhapticsSDK2.h"
#include "BhapticsStructs.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HeadMountedDisplayFunctionLibrary.h"
#include "HeadMountedDisplayTypes.h"
#include "Misc/App.h"

DEFINE_LOG_CATEGORY_STATIC(LogVBoRGloveHaptics, Log, All);

namespace
{
	TAutoConsoleVariable<int32> CVarGloveHaptics(TEXT("vBoR.GloveHaptics"), 1,
		TEXT("bHaptics TactGlove contact vibration. 1 = on (only when a glove is connected), 0 = off."));

	// bHaptics device positions (BhapticsSDK2.h PlayWaveform doc: GloveL = 8, GloveR = 9)
	constexpr int32 GlovePosition[2] = {8, 9};

	const EHandKeypoint PointKeys[VBoRGlovePointCount] = {EHandKeypoint::ThumbTip, EHandKeypoint::IndexTip,
		EHandKeypoint::MiddleTip, EHandKeypoint::RingTip, EHandKeypoint::LittleTip, EHandKeypoint::Palm};
	const TCHAR* PointNames[VBoRGlovePointCount] = {TEXT("thumb"), TEXT("index"), TEXT("middle"), TEXT("ring"), TEXT("little"), TEXT("palm")};
}

bool FVBoRGloveContactPulse::Update(bool bTracked, bool bTouching, double NowSeconds, double CooldownSeconds)
{
	if (!bTracked)
	{
		bWasTracked = false;
		bWasTouching = false;
		return false;
	}
	// First tracked frame: take state as is (hand may reappear inside geometry)
	const bool bEntered = bWasTracked && bTouching && !bWasTouching;
	bWasTracked = true;
	bWasTouching = bTouching;
	if (!bEntered || NowSeconds - LastPulseSeconds < CooldownSeconds) { return false; }
	LastPulseSeconds = NowSeconds;
	return true;
}

UVBoRGloveHapticsComponent::UVBoRGloveHapticsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
}

void UVBoRGloveHapticsComponent::SetGloveHapticsEnabled(bool bEnable)
{
	bEnabled = bEnable;
	if (!bEnable) { for (auto& Hand : Pulses) { for (auto& Pulse : Hand) { Pulse.Reset(); } } }
}

bool UVBoRGloveHapticsComponent::ShouldRun() const
{
	const UWorld* World = GetWorld();
	// Skip automation (avoid bHaptics Player auto-launch in tests) and editor worlds
	return bEnabled && CVarGloveHaptics.GetValueOnGameThread() != 0 && World && World->IsGameWorld() && !GIsAutomationTesting;
}

void UVBoRGloveHapticsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!ShouldRun())
	{
		bGloveConnected[0] = bGloveConnected[1] = false;
		NextDeviceCheck = 0;
		return;
	}
	const double Now = FApp::GetCurrentTime();
	if (Now >= NextDeviceCheck) { RefreshDevices(Now); }
	for (int32 Hand = 0; Hand < 2; ++Hand)
	{
		if (bGloveConnected[Hand]) { UpdateHand(Hand, Now); }
	}
}

void UVBoRGloveHapticsComponent::RefreshDevices(double Now)
{
	NextDeviceCheck = Now + FMath::Max(0.5f, DeviceCheckSeconds);
	bool bNow[2] = {false, false};
	if (UBhapticsSDK2::IsBhapticsAvailable())
	{
		bLoggedUnavailable = false;
		for (const FBhapticsDevice& Device : UBhapticsSDK2::GetBhapticsDevices())
		{
			for (int32 Hand = 0; Hand < 2; ++Hand) { bNow[Hand] |= Device.Connected && Device.Position == GlovePosition[Hand]; }
		}
	}
	else if (!bLoggedUnavailable)
	{
		bLoggedUnavailable = true;
		UE_LOG(LogVBoRGloveHaptics, Log, TEXT("Glove haptics idle: bHaptics unavailable (Player app not running or Project Settings > bHaptics config missing)"));
	}
	for (int32 Hand = 0; Hand < 2; ++Hand)
	{
		if (bNow[Hand] == bGloveConnected[Hand]) { continue; }
		bGloveConnected[Hand] = bNow[Hand];
		for (auto& Pulse : Pulses[Hand]) { Pulse.Reset(); }
		UE_LOG(LogVBoRGloveHaptics, Log, TEXT("Glove haptics: %s glove %s"), Hand == 0 ? TEXT("left") : TEXT("right"), bNow[Hand] ? TEXT("connected") : TEXT("disconnected"));
	}
}

void UVBoRGloveHapticsComponent::UpdateHand(int32 HandIndex, double Now)
{
	// ── 1) Read raw tracked keypoints (not poke-limited visual hand, U-06) ──
	FXRHandTrackingState State;
	UHeadMountedDisplayFunctionLibrary::GetHandTrackingState(GetOwner(), EXRSpaceType::UnrealWorldSpace,
		HandIndex == 0 ? EControllerHand::Left : EControllerHand::Right, State);
	const bool bTracked = State.bValid && State.TrackingStatus == ETrackingStatus::Tracked;

	// ── 2) Contact test per point (complex collision: CAD shells often lack simple collision) ──
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(VBoRGloveContact), true, GetOwner());
	const FCollisionShape Sphere = FCollisionShape::MakeSphere(FMath::Max(0.1f, ContactRadius));

	TArray<int32> Motors;
	Motors.Init(0, FMath::Max(1, MotorCount));
	bool bAny = false;
	for (int32 Point = 0; Point < VBoRGlovePointCount; ++Point)
	{
		const int32 Key = static_cast<int32>(PointKeys[Point]);
		const bool bPointTracked = bTracked && State.HandKeyLocations.IsValidIndex(Key) && !State.HandKeyLocations[Key].ContainsNaN();
		bool bTouching = false;
		FOverlapResult Hit;
		if (bPointTracked && (Point < 5 || bPalmContact))
		{
			TArray<FOverlapResult> Hits;
			bTouching = GetWorld()->OverlapMultiByObjectType(Hits, State.HandKeyLocations[Key], FQuat::Identity, Objects, Sphere, Params);
			if (bTouching) { Hit = Hits[0]; }
		}
		if (!Pulses[HandIndex][Point].Update(bPointTracked, bTouching, Now, CooldownSeconds)) { continue; }
		bAny = true;
		const int32 Motor = PointMotors.IsValidIndex(Point) ? PointMotors[Point] : -1;
		if (Motors.IsValidIndex(Motor)) { Motors[Motor] = FMath::Clamp(Intensity, 1, 100); }
		if (bLogContacts)
		{
			UE_LOG(LogVBoRGloveHaptics, Log, TEXT("Glove pulse: %s %s -> %s"), HandIndex == 0 ? TEXT("L") : TEXT("R"),
				PointNames[Point], Hit.GetActor() ? *Hit.GetActor()->GetName() : TEXT("?"));
		}
	}

	// ── 3) One request per hand per frame. Designed event replaces per-finger pulse (whole-glove pattern) ──
	if (!bAny) { return; }
	const FString& Event = HandIndex == 0 ? ContactEventLeft : ContactEventRight;
	if (Event.IsEmpty())
	{
		if (Motors.ContainsByPredicate([](int32 Value) { return Value > 0; }))
		{
			UBhapticsSDK2::PlayDot(GlovePosition[HandIndex], Motors, FMath::Max(0.05f, PulseSeconds));
		}
		return;
	}
	const int32 RequestId = UBhapticsSDK2::PlayHapticWithOption(Event, FMath::Max(0.0f, EventIntensityScale), FMath::Max(0.01f, EventDurationScale));
	// -1 = name not deployed or Player gone. Warn once per name (typo check)
	if (RequestId < 0 && !FailedEvents.Contains(Event))
	{
		FailedEvents.Add(Event);
		UE_LOG(LogVBoRGloveHaptics, Warning, TEXT("Glove haptics: event '%s' failed to play (check name in bHaptics Designer and Project Settings > bHaptics deploy)"), *Event);
	}
}
