//Copyright bHaptics Inc. All Rights Reserved 2022~


#include "BhapticsSDK2.h"
#if PLATFORM_WINDOWS || PLATFORM_MAC
#include "BhapticsCPP/BhapticsCPP.h"
#endif
#include "BhapticsRequest.h"
#include "BhapticsSettings.h"
#include "BhapticsGameConfig.h"

#include "BhapticsTactHubGameSubsystem.h"

bool Initialized = false;
bool IsConfigurationFailed = false;

bool UBhapticsSDK2::AutoLaunchPlayer = true;

void UBhapticsSDK2::Initialize()
{
	if (Initialized) {

#if WITH_EDITOR
		UBhapticsSDK2::Destroy();
#else
		// TODO checck if it's working as expected
		return;
#endif
	}

	IsConfigurationFailed = false;

	UBhapticsSettings* Setting = TryLoadBhapticsConfig();
	if (Setting == NULL) 
	{
		IsConfigurationFailed = true;
		return;
	}

	AutoLaunchPlayer = Setting->AutoLaunchPlayer;
	BhapticsRequest::InitializePermissionOption(Setting->AppId, Setting->ApiKey, Setting->DefaultConfig, false, AutoLaunchPlayer);
	IsConfigurationFailed = false;

	UBhapticsTactHubGameSubsystem::InitializeSDK(Setting->AppId, Setting->ApiKey);

	Initialized = true;

}

bool UBhapticsSDK2::TryInitializeAndCheck() {
	if (!Initialized && !IsConfigurationFailed) {
		UBhapticsSDK2::Initialize();
	}
	return BhapticsRequest::IsBhapticsAvailable(AutoLaunchPlayer);
}

UBhapticsSettings* UBhapticsSDK2::TryLoadBhapticsConfig() {
	UBhapticsGameConfig* gameConfig = GetMutableDefault<UBhapticsGameConfig>();
	UObject* SettingAsset = gameConfig->Configuration.TryLoad();

	if (SettingAsset == NULL) 
	{
		return NULL;
	}

	UBhapticsSettings* Setting = Cast<UBhapticsSettings>(SettingAsset);

	if (Setting == NULL) {
		return NULL;
	}
	return Setting;
}


int UBhapticsSDK2::PlayHaptic(FString eventName)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = GetRequestId();

	UBhapticsTactHubGameSubsystem::PlayHaptic(eventName, RequestId);

	return BhapticsRequest::PlayHaptic(eventName, RequestId);
}

int UBhapticsSDK2::PlayHapticWithOption(FString eventName, float intensity, float duration, float angleX, float offsetY, int requestId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = requestId < 0 ? GetRequestId() : requestId;

	UBhapticsTactHubGameSubsystem::PlayHapticWithOptions(eventName, RequestId, intensity, duration, angleX, offsetY);

	return BhapticsRequest::Play(eventName, RequestId, intensity, duration, angleX, offsetY);
}

int UBhapticsSDK2::PlayWithStartTime(FString eventName, int startMillis, float intensity, float duration, float angleX, float offsetY, int requestId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = requestId < 0 ? GetRequestId() : requestId;

	UBhapticsTactHubGameSubsystem::PlayHapticWithStartTime(eventName, RequestId, startMillis, intensity, duration, angleX, offsetY);

	return BhapticsRequest::PlayHapticWithStartTime(eventName, RequestId, startMillis, intensity, duration, angleX, offsetY);
}

int UBhapticsSDK2::PlayDot(int position, TArray<int> motorValues, float seconds)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = GetRequestId();

	UBhapticsTactHubGameSubsystem::PlayMotors(RequestId, position, seconds * 1000, motorValues);

	return BhapticsRequest::PlayDot(RequestId, position, seconds, motorValues);
}

int UBhapticsSDK2::PlayPath(int position, TArray<float> x, TArray<float> y, TArray<int> motorValues, float seconds)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = GetRequestId();

	UBhapticsTactHubGameSubsystem::PlayPath(position, RequestId, seconds * 1000, x, y, motorValues);

	return BhapticsRequest::PlayPath(RequestId, position, seconds, x, y, motorValues);
}

int UBhapticsSDK2::PlayWaveform(int position, TArray<int> motorIntensities, TArray<EBhapticsGlovePlayTime> playTimeValues, TArray<EBhapticsGloveShapeValue> shapeValues, int frequency, int repeatCount)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}

	const int RequestId = GetRequestId();

	UBhapticsTactHubGameSubsystem::PlayWaveform(RequestId, position, playTimeValues, shapeValues, motorIntensities);

	return BhapticsRequest::PlayWaveform(RequestId, position, motorIntensities, playTimeValues, shapeValues, frequency, repeatCount);
}

int UBhapticsSDK2::PlayLoop(FString eventId, float intensity, float duration, float angleX, float offsetY, int interval, int maxCount)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return -1;
	}
	const int RequestId = GetRequestId();

	UBhapticsTactHubGameSubsystem::PlayLoopHapticWithOptions(eventId, RequestId, intensity, duration, angleX, offsetY, interval, maxCount);

	return BhapticsRequest::PlayLoop(eventId, RequestId, intensity, duration, angleX, offsetY, interval, maxCount);
}

bool UBhapticsSDK2::StopHapticByEventId(FString eventId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	UBhapticsTactHubGameSubsystem::StopByEventName(eventId);

	return BhapticsRequest::StopByEventId(eventId);
}

bool UBhapticsSDK2::StopHapticByRequestId(int requestId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	UBhapticsTactHubGameSubsystem::StopByRequestId(requestId);

	return BhapticsRequest::StopByRequestId(requestId);
}

bool UBhapticsSDK2::StopHaptic()
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	UBhapticsTactHubGameSubsystem::StopAll();

	return BhapticsRequest::Stop();
}

void UBhapticsSDK2::PauseHapticByEventId(FString eventId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return;
	}

	UBhapticsTactHubGameSubsystem::PauseByEventId(eventId);

	BhapticsRequest::Pause(eventId);
}

void UBhapticsSDK2::ResumeHapticByEventId(FString eventId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return;
	}

	UBhapticsTactHubGameSubsystem::ResumeByEventId(eventId);

	BhapticsRequest::Resume(eventId);
}

void UBhapticsSDK2::Ping(FBhapticsDevice device)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return;
	}
	UBhapticsTactHubGameSubsystem::Ping(device);

	BhapticsRequest::Ping(device);
}

void UBhapticsSDK2::PingAll()
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return;
	}
	UBhapticsTactHubGameSubsystem::PingAll();

	BhapticsRequest::PingAll();
}

void UBhapticsSDK2::SwapPosition(FBhapticsDevice device)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return;
	}
	UBhapticsTactHubGameSubsystem::SwapPosition(device);

	BhapticsRequest::SwapPosition(device);
}

bool UBhapticsSDK2::IsPlaying()
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}
	return BhapticsRequest::IsPlaying();
}

bool UBhapticsSDK2::IsPlayingByRequestId(int requestId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	return BhapticsRequest::IsPlayingByRequestId(requestId);
}

bool UBhapticsSDK2::IsPlayingByEventId(FString eventId)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	return BhapticsRequest::IsPlayingByEventId(eventId);
}

void UBhapticsSDK2::Destroy()
{
	BhapticsRequest::Destroy();
	Initialized = false;
	IsConfigurationFailed = false;
}

bool UBhapticsSDK2::IsBhapticsAvailable() 
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return false;
	}

	return Initialized && !IsConfigurationFailed;
}

int UBhapticsSDK2::GetRequestId()
{
	const int32 RequestId = FMath::RandRange(1, INT_MAX);
	return RequestId;
}

TArray<FBhapticsDevice> UBhapticsSDK2::GetBhapticsDevices()
{
	if (!UBhapticsSDK2::TryInitializeAndCheck()) {
		return TArray<FBhapticsDevice>();
	}

	return BhapticsRequest::GetDevices();
}

FBhapticsRotationOption UBhapticsSDK2::ProjectToVest(FVector Location, UPrimitiveComponent* HitComponent, float HalfHeight)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck())
	{
		return FBhapticsRotationOption(0, 0);
	}

	return BhapticsRequest::ProjectToVest(Location, HitComponent, HalfHeight);
}

FBhapticsRotationOption UBhapticsSDK2::ProjectToVestLocation(FVector ContactLocation, FVector PlayerLocation, FRotator PlayerRotation)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck())
	{
		return FBhapticsRotationOption(0, 0);
	}

	return BhapticsRequest::ProjectToVestLocation(ContactLocation, PlayerLocation, PlayerRotation);
}

FBhapticsRotationOption UBhapticsSDK2::CustomProjectToVest(FVector Location, UPrimitiveComponent* HitComponent, float HalfHeight, FVector UpVector, FVector ForwardVector)
{
	if (!UBhapticsSDK2::TryInitializeAndCheck())
	{
		return FBhapticsRotationOption(0, 0);
	}

	return BhapticsRequest::CustomProjectToVest(Location, HitComponent, HalfHeight, UpVector, ForwardVector);
}


