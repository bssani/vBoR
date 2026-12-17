#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "VBoRGloveHaptics.generated.h"

// Contact points per hand: thumb, index, middle, ring, little tip, palm
inline constexpr int32 VBoRGlovePointCount = 6;

// Edge + cooldown per contact point. No pulse on tracking recovery (no catch-up of lost frames)
struct VBOR_API FVBoRGloveContactPulse
{
	bool Update(bool bTracked, bool bTouching, double NowSeconds, double CooldownSeconds);
	void Reset() { *this = FVBoRGloveContactPulse(); }
private:
	bool bWasTracked = false;
	bool bWasTouching = false;
	double LastPulseSeconds = -1.e9;
};

// bHaptics TactGlove vibration on virtual contact (experiment, off without glove)
UCLASS(ClassGroup = (VBoR), meta = (BlueprintSpawnableComponent))
class VBOR_API UVBoRGloveHapticsComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UVBoRGloveHapticsComponent();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UFUNCTION(BlueprintCallable, Category = "Glove haptics")
	void SetGloveHapticsEnabled(bool bEnable);
	UFUNCTION(BlueprintPure, Category = "Glove haptics")
	bool IsGloveConnected(int32 HandIndex) const { return HandIndex >= 0 && HandIndex < 2 && bGloveConnected[HandIndex]; }

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (DisplayName = "Enable glove haptics", ToolTip = "Master switch. Console vBoR.GloveHaptics 0 also turns it off at runtime. Does nothing without a connected TactGlove."))
	bool bEnabled = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (ClampMin = "1", ClampMax = "100", ToolTip = "Motor strength on contact (bHaptics 1-100). Simple pulse only; designed event uses its own strength."))
	int32 Intensity = 60;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (Units = "s", ClampMin = "0.05", ToolTip = "Pulse length per contact. bHaptics recommends 0.1 s or more."))
	float PulseSeconds = 0.1f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (Units = "cm", ClampMin = "0.1", ToolTip = "Sphere radius around each fingertip/palm used to detect contact with virtual geometry."))
	float ContactRadius = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (Units = "s", ClampMin = "0", ToolTip = "Minimum time between pulses on the same point (stops buzzing from tracking jitter at a surface)."))
	float CooldownSeconds = 0.15f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (DisplayName = "Palm contact vibrates", ToolTip = "Also pulse the palm/wrist motor when the palm touches geometry."))
	bool bPalmContact = true;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (ClampMin = "1", ToolTip = "Motors per glove. TactGlove DK2 = 6, DK3 = 8."))
	int32 MotorCount = 6;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (EditFixedSize, ToolTip = "Motor index per contact point: thumb, index, middle, ring, little, palm. -1 = no motor."))
	TArray<int32> PointMotors = {0, 1, 2, 3, 4, 5};
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics|Designed event", meta = (ToolTip = "bHaptics Designer event for left glove contact (name as deployed on developer.bhaptics.com). Empty = simple motor pulse per finger."))
	FString ContactEventLeft;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics|Designed event", meta = (ToolTip = "bHaptics Designer event for right glove contact. Empty = simple motor pulse per finger."))
	FString ContactEventRight;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics|Designed event", meta = (ClampMin = "0", ToolTip = "Multiplier on the designed event's intensity."))
	float EventIntensityScale = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics|Designed event", meta = (ClampMin = "0.01", ToolTip = "Multiplier on the designed event's duration."))
	float EventDurationScale = 1.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (Units = "s", ClampMin = "0.5", ToolTip = "How often to ask bHaptics Player which gloves are connected."))
	float DeviceCheckSeconds = 2.0f;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glove haptics", meta = (ToolTip = "Log each contact pulse with the touched actor (tuning only)."))
	bool bLogContacts = false;

private:
	void RefreshDevices(double Now);
	void UpdateHand(int32 HandIndex, double Now);
	bool ShouldRun() const;

	FVBoRGloveContactPulse Pulses[2][VBoRGlovePointCount];
	bool bGloveConnected[2] = {false, false};
	double NextDeviceCheck = 0;
	bool bLoggedUnavailable = false;
	TSet<FString> FailedEvents;
};
