//Copyright bHaptics Inc. All Rights Reserved 2022~


#include "BhapticsRequest.h"
#include "JsonObjectConverter.h"

#if PLATFORM_ANDROID
#include "Android/AndroidJNI.h"
#include "Android/AndroidApplication.h"
#elif PLATFORM_WINDOWS || PLATFORM_MAC
#include "BhapticsCPP/BhapticsCPP.h"
#endif
#include <string>

#if PLATFORM_ANDROID
jmethodID PlayDotMethodId;
jmethodID PlayGloveMethodId;
jmethodID PlayPathMethodId;
jmethodID PlayLoopMethodId;
jmethodID PlayWithStartTimeMethodId;
jmethodID InitializePermissionMethodId;

jmethodID IsBhapticsAvailableMethodId;

jmethodID IsPlayingByRequestIdMethodId;
jmethodID IsPlayingByEventIdMethodId;
jmethodID IsPlayingMethodId;

jmethodID GetDevicesMethodId;
jmethodID PingMethodId;
jmethodID PingAllMethodId;
jmethodID SwapPositionMethodId;


jmethodID StopAllMethodId;
jmethodID StopByRequestIdMethodId;
jmethodID StopByEventIdMethodId;

jmethodID PauseMethodId;
jmethodID ResumeMethodId;

void FindMethods() {
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		PlayWithStartTimeMethodId = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PlayWithStartTime", "(Ljava/lang/String;IIFFFF)I", false);
		PlayDotMethodId = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PlayDot", "(II[I)I", false);
		PlayGloveMethodId = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PlayGlove", "(I[I[I[III)I", false);
		PlayPathMethodId = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PlayPath", "(II[F[F[I)I", false);
		PlayLoopMethodId = FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PlayLoop", "(Ljava/lang/String;IFFFFII)I", false);
		
		InitializePermissionMethodId = FJavaWrapper::FindMethod(
			Env, FJavaWrapper::GameActivityClassID,
			"AndroidThunkJava_InitializeWithPermission", "(Ljava/lang/String;Ljava/lang/String;Ljava/lang/String;Z)V", false);

		IsBhapticsAvailableMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_IsBhapticsAvailable", "()Z", false);

		IsPlayingByEventIdMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_IsPlayingByEventId", "(Ljava/lang/String;)Z", false);
		IsPlayingByRequestIdMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_IsPlayingByRequestId", "(I)Z", false);
		IsPlayingMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_IsPlaying", "()Z", false);
		
		SwapPositionMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_SwapPosition", "(Ljava/lang/String;)V", false);
		PingMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_Ping", "(Ljava/lang/String;)V", false);
		PingAllMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_PingAll", "()V", false);
		
		
		GetDevicesMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_getDeviceList", "()Ljava/lang/String;", false);
		

		StopAllMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_StopAll", "()Z", false);
		StopByRequestIdMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_StopByRequestId", "(I)Z", false);
		StopByEventIdMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_StopByEventId", "(Ljava/lang/String;)Z", false);

		PauseMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_Pause", "(Ljava/lang/String;)V", false);
		ResumeMethodId =
			FJavaWrapper::FindMethod(Env, FJavaWrapper::GameActivityClassID, "AndroidThunkJava_Resume", "(Ljava/lang/String;)V", false);
	}
}
#endif


bool isBhapticsAvailable = false;
bool isBhapticsAvailableChecked = false;

int64 lastDeviceListCheckTime = 0;
TArray<FBhapticsDevice> DeviceList;


#if PLATFORM_ANDROID
JNI_METHOD void Java_com_epicgames_ue4_GameActivity_onRefreshPairedInfo(JNIEnv* jenv, jobject thiz)
{
	isBhapticsAvailableChecked = false;
}

JNI_METHOD void Java_com_epicgames_unreal_GameActivity_onRefreshPairedInfo(JNIEnv* jenv, jobject thiz)
{
	isBhapticsAvailableChecked = false;
}
#endif

void BhapticsRequest::InitializePermissionOption(FString app, FString key, FString defaultConfig, bool requestPermission, bool bAutoLaunchPlayer)
{
	UE_LOG(LogTemp, Log, TEXT("BhapticsRequest:InitializePermissionOption %s"), *app);
	
#if PLATFORM_ANDROID
	FindMethods();
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring appStrJava = Env->NewStringUTF(TCHAR_TO_UTF8(*app));
		jstring keyStrJava = Env->NewStringUTF(TCHAR_TO_UTF8(*key));
		jstring defaultConfigJava = Env->NewStringUTF(TCHAR_TO_UTF8(*defaultConfig));

		UE_LOG(LogTemp, Log, TEXT("BhapticsRequest::Initialize Android %s"), *app);
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, InitializePermissionMethodId, appStrJava, keyStrJava, defaultConfigJava, requestPermission);

		Env->DeleteLocalRef(appStrJava);
		Env->DeleteLocalRef(keyStrJava);
		Env->DeleteLocalRef(defaultConfigJava);
	}

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string appStr(TCHAR_TO_UTF8(*app));
	std::string keyStr(TCHAR_TO_UTF8(*key));
	std::string defaultConfigStr(TCHAR_TO_UTF8(*defaultConfig));

	registryAndInit(keyStr.c_str(), appStr.c_str(), defaultConfigStr.c_str());
#endif

	BhapticsRequest::IsBhapticsAvailable(bAutoLaunchPlayer);
}


bool BhapticsRequest::IsBhapticsAvailable(bool bAutoLaunchPlayer)
{
	if (isBhapticsAvailableChecked)
	{
		return isBhapticsAvailable;
	}


#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		isBhapticsAvailable = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, IsBhapticsAvailableMethodId);
		isBhapticsAvailableChecked = true;
	}

	return isBhapticsAvailable;

#elif PLATFORM_WINDOWS
	if (!isPlayerInstalled())
	{
		isBhapticsAvailable = false;
		isBhapticsAvailableChecked = true;
		return isBhapticsAvailable;
	}

	if (!isPlayerRunning())
	{
		launchPlayer(bAutoLaunchPlayer);
	}

	isBhapticsAvailable = true;
	isBhapticsAvailableChecked = true;
	return isBhapticsAvailable;
	
#elif PLATFORM_MAC
    isBhapticsAvailable = wsIsConnected();

    if (isBhapticsAvailable)
    {
        isBhapticsAvailableChecked = true;
    }
    return isBhapticsAvailable;

#else
	isBhapticsAvailable = true;
	isBhapticsAvailableChecked = true;

	return isBhapticsAvailable;
#endif
}

int BhapticsRequest::PlayHaptic(FString eventName, int requestId)
{
	return Play(eventName, requestId, 1, 1, 0, 0);
}

int BhapticsRequest::Play(FString eventId, int requestId, float intensity, float duration, float angleX, float offsetY)
{
	return PlayHapticWithStartTime(eventId, requestId, 0, intensity, duration, angleX, offsetY);
}

int BhapticsRequest::PlayHapticWithStartTime(FString eventId, int requestId, int startMillis, float intensity, float duration, float angleX, float offsetY)
{
	if (!isBhapticsAvailable)
	{
		return -1;
	}
#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		int res = FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis, PlayWithStartTimeMethodId, eventIdJava, requestId, startMillis, intensity, duration, angleX, offsetY);
		Env->DeleteLocalRef(eventIdJava);
		return res;
	}
	return -1;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventNameStr(TCHAR_TO_UTF8(*eventId));
	return playWithStartTime(eventNameStr.c_str(), requestId, startMillis, intensity, duration, angleX, offsetY, -1);
#else
	return requestId;
#endif
}

int BhapticsRequest::PlayDot(int requestId, int position, float duration, TArray<int> motorValues)
{
	if (!isBhapticsAvailable)
	{
		return -1;
	}

	int durationInt = (int)(duration * 1000);

	TArray<int32> Motors;
	Motors.Reserve(motorValues.Num());
	for (int i = 0; i < motorValues.Num(); ++i) {
		Motors.Add(FMath::Clamp(motorValues[i], 0, 100));
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jintArray motorValuesJava = Env->NewIntArray(Motors.Num());
		Env->SetIntArrayRegion(motorValuesJava, 0, Motors.Num(), reinterpret_cast<const jint*>(Motors.GetData()));

		int res = FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis, PlayDotMethodId, position, durationInt, motorValuesJava);
		Env->DeleteLocalRef(motorValuesJava);
		return res;
	}
	return -1;

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	return playDot(requestId, position, durationInt, Motors.GetData(), Motors.Num(), -1);
#else
	return requestId;
#endif
}

int BhapticsRequest::PlayPath(
	int requestId, int position, const float durationSeconds,
	const TArray<float>& X,
	const TArray<float>& Y,
	const TArray<int>& intensities)
{
	if (!isBhapticsAvailable)
	{
		return -1;
	}


	if (X.Num() != Y.Num() || intensities.Num() != X.Num())
	{
		UE_LOG(LogTemp, Error, TEXT("BhapticsRequest::PlayPath  - 'x, y, motorValues' necessarily require same size."));
		return -1;
	}

	int durationMillis = (int)(durationSeconds * 1000);

	TArray<int32> Motors;
	Motors.Reserve(intensities.Num());
	for (int i = 0; i < intensities.Num(); ++i) {
		Motors.Add(FMath::Clamp(intensities[i], 0, 100));
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jintArray motorIntensitiesJava = Env->NewIntArray(Motors.Num());
		jfloatArray xValuesJava = Env->NewFloatArray(X.Num());
		jfloatArray yValuesJava = Env->NewFloatArray(Y.Num());

		Env->SetIntArrayRegion(motorIntensitiesJava, 0, Motors.Num(), reinterpret_cast<const jint*>(Motors.GetData()));
		Env->SetFloatArrayRegion(xValuesJava, 0, X.Num(), reinterpret_cast<const jfloat*>(X.GetData()));
		Env->SetFloatArrayRegion(yValuesJava, 0, Y.Num(), reinterpret_cast<const jfloat*>(Y.GetData()));

		int res = FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis,
			PlayPathMethodId, position, durationMillis,
			xValuesJava, yValuesJava, motorIntensitiesJava);
		Env->DeleteLocalRef(motorIntensitiesJava);
		Env->DeleteLocalRef(xValuesJava);
		Env->DeleteLocalRef(yValuesJava);
		return res;
	}
	return -1;

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	return playPath(requestId, position, durationMillis, X.GetData(), Y.GetData(), Motors.GetData(), Motors.Num(), -1);
#else
	return requestId;
#endif
}

int BhapticsRequest::PlayWaveform(int requestId, int position, TArray<int> motorIntensities, TArray<EBhapticsGlovePlayTime> playTimeValues, TArray<EBhapticsGloveShapeValue> shapeValues, int frequency, int repeatCount)
{
	if (!isBhapticsAvailable)
	{
		return -1;
	}

	// DK2 = 6 motors, DK3 = 8 motors
	const int MotorLen = motorIntensities.Num();
	if ((MotorLen != 6 && MotorLen != 8) || playTimeValues.Num() != MotorLen || shapeValues.Num() != MotorLen)
	{
		UE_LOG(LogTemp, Error, TEXT("BhapticsRequest::PlayWaveform  - 'motorValues, playTimeValues, shapeValues' require 6 (DK2) or 8 (DK3) values each, all the same length."));
		return -1;
	}

	// Convert + pad into the 8-slot DK3 layout. A 6-motor DK2 input leaves the last two slots at 0.
	// (playTimeValues / shapeValues are enum arrays, so they must be converted to int regardless.)
	TArray<int32> Motors;     Motors.SetNumZeroed(8);
	TArray<int32> PlayTimes;  PlayTimes.SetNumZeroed(8);
	TArray<int32> Shapes;     Shapes.SetNumZeroed(8);
	for (int i = 0; i < MotorLen; ++i)
	{
		Motors[i] = FMath::Clamp(motorIntensities[i], 0, 100);
		PlayTimes[i] = (int)playTimeValues[i];
		Shapes[i] = (int)shapeValues[i];
	}

#if PLATFORM_ANDROID
	// Always send the 8-slot DK3 payload (a 6-motor DK2 input was zero-padded above).
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jintArray motorIntensitiesJava = Env->NewIntArray(8);
		jintArray playTimeValuesJava = Env->NewIntArray(8);
		jintArray shapeValuesJava = Env->NewIntArray(8);

		Env->SetIntArrayRegion(motorIntensitiesJava, 0, 8, reinterpret_cast<const jint*>(Motors.GetData()));
		Env->SetIntArrayRegion(playTimeValuesJava, 0, 8, reinterpret_cast<const jint*>(PlayTimes.GetData()));
		Env->SetIntArrayRegion(shapeValuesJava, 0, 8, reinterpret_cast<const jint*>(Shapes.GetData()));

		int res = FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis, PlayGloveMethodId, position, motorIntensitiesJava, playTimeValuesJava, shapeValuesJava, frequency, repeatCount);
		Env->DeleteLocalRef(motorIntensitiesJava);
		Env->DeleteLocalRef(playTimeValuesJava);
		Env->DeleteLocalRef(shapeValuesJava);
		return res;
	}
	return -1;

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	// Always send the 8-slot DK3 payload (a 6-motor DK2 input was zero-padded above).
	return playWaveformDk3(requestId, position, Motors.GetData(), PlayTimes.GetData(), Shapes.GetData(), frequency, repeatCount, 8);
#else
	return requestId;
#endif
}

int BhapticsRequest::PlayLoop(FString eventId, int requestId, float intensity, float duration, float angleX, float offsetY, int interval, int maxCount)
{
	if (!isBhapticsAvailable)
	{
		return -1;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		int res = FJavaWrapper::CallIntMethod(Env, FJavaWrapper::GameActivityThis, PlayLoopMethodId, eventIdJava, requestId, intensity, duration, angleX, offsetY, interval, maxCount);
		Env->DeleteLocalRef(eventIdJava);
		return res;
	}
	return -1;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventNameStr(TCHAR_TO_UTF8(*eventId));
	return playLoop(eventNameStr.c_str(), requestId, intensity, duration, angleX, offsetY, interval, maxCount, -1);
#else
	return requestId;
#endif
}

bool BhapticsRequest::IsPlaying()
{
	if (!isBhapticsAvailable)
	{
		return false;
	}


#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, IsPlayingMethodId);
		return res;
	}
	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	return isPlaying();
#else
	return false;
#endif
}

bool BhapticsRequest::IsPlayingByRequestId(int requestId)
{
	if (!isBhapticsAvailable)
	{
		return false;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, IsPlayingByRequestIdMethodId, requestId);
		return res;
	}
	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	return isPlayingByRequestId(requestId);
#else
	return false;
#endif
}

bool BhapticsRequest::IsPlayingByEventId(FString eventId)
{
	if (!isBhapticsAvailable)
	{
		return false;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, IsPlayingByEventIdMethodId, eventIdJava);
		Env->DeleteLocalRef(eventIdJava);
		return res;
	}

	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventIdStr(TCHAR_TO_UTF8(*eventId));
	return isPlayingByEventId(eventIdStr.c_str());
#else
	return false;
#endif
}

TArray<FBhapticsDevice> BhapticsRequest::GetDevices()
{
	if (!isBhapticsAvailable)
	{
		return TArray<FBhapticsDevice>();
	}

	FDateTime Time = FDateTime::Now();
	int64 Timestamp = (int64)(Time.GetTicks() / ETimespan::TicksPerMillisecond);
	if (Timestamp - lastDeviceListCheckTime < 1000) {
		return DeviceList;
	}

	lastDeviceListCheckTime = Timestamp;

#if PLATFORM_ANDROID

	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring jstr = (jstring) FJavaWrapper::CallObjectMethod(Env, FJavaWrapper::GameActivityThis, GetDevicesMethodId);
		if (jstr == nullptr)
		{
			return TArray<FBhapticsDevice>();
		}
		const char* nativeDeviceListString = Env->GetStringUTFChars(jstr, 0);
		FString DevicesListString = FString(nativeDeviceListString);

		Env->ReleaseStringUTFChars(jstr, nativeDeviceListString);
		Env->DeleteLocalRef(jstr);

		if (!FJsonObjectConverter::JsonArrayStringToUStruct(DevicesListString, &DeviceList, 0, 0))
		{
			return TArray<FBhapticsDevice>();
		}
		return DeviceList;
	}
	return TArray<FBhapticsDevice>();


#elif PLATFORM_WINDOWS || PLATFORM_MAC
	const char* deviceInfoPtr = getDeviceInfoJson();
	std::string deviceStr = deviceInfoPtr != nullptr ? deviceInfoPtr : "";

	if (!wsIsConnected()) {
		DeviceList = TArray<FBhapticsDevice>();
		return TArray<FBhapticsDevice>();
	}


	FString deviceFString(deviceStr.c_str());

	if (!FJsonObjectConverter::JsonArrayStringToUStruct(deviceFString, &DeviceList, 0, 0))
	{
		return TArray<FBhapticsDevice>();
	}
	return DeviceList;
#else
	return DeviceList;
#endif
}

void BhapticsRequest::Ping(FBhapticsDevice device)
{
	if (!isBhapticsAvailable)
	{
		return;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring deviceIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*device.Address));
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, PingMethodId, deviceIdJava);
		Env->DeleteLocalRef(deviceIdJava);
	}

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string addrStr(TCHAR_TO_UTF8(*device.Address));
	ping(addrStr.c_str());
#endif
}

void BhapticsRequest::PingAll()
{
	if (!isBhapticsAvailable)
	{
		return;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, PingAllMethodId);
	}

#elif PLATFORM_WINDOWS || PLATFORM_MAC
	pingAll();
#endif
}

void BhapticsRequest::SwapPosition(FBhapticsDevice device)
{
	if (!isBhapticsAvailable)
	{
		return;
	}


#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring deviceIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*device.Address));
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, SwapPositionMethodId, deviceIdJava);
		Env->DeleteLocalRef(deviceIdJava);
	}
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string addrStr(TCHAR_TO_UTF8(*device.Address));
	swapPosition(addrStr.c_str());
#endif
}

bool BhapticsRequest::StopByEventId(FString eventId)
{
	if (!isBhapticsAvailable)
	{
		return false;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, StopByEventIdMethodId, eventIdJava);
		Env->DeleteLocalRef(eventIdJava);
		return res;
	}
	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventIdStr(TCHAR_TO_UTF8(*eventId));

	stopByEventId(eventIdStr.c_str());
	return true;
#else
	return false;
#endif
}

void BhapticsRequest::Pause(FString eventId)
{
	if (!isBhapticsAvailable)
	{
		return;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, PauseMethodId, eventIdJava);
		Env->DeleteLocalRef(eventIdJava);
	}
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventIdStr(TCHAR_TO_UTF8(*eventId));
	pauseEvent(eventIdStr.c_str());
#endif
}

void BhapticsRequest::Resume(FString eventId)
{
	if (!isBhapticsAvailable)
	{
		return;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		jstring eventIdJava = Env->NewStringUTF(TCHAR_TO_UTF8(*eventId));
		FJavaWrapper::CallVoidMethod(Env, FJavaWrapper::GameActivityThis, ResumeMethodId, eventIdJava);
		Env->DeleteLocalRef(eventIdJava);
	}
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	std::string eventIdStr(TCHAR_TO_UTF8(*eventId));
	resume(eventIdStr.c_str());
#endif
}

bool BhapticsRequest::StopByRequestId(int requestId)
{
	if (!isBhapticsAvailable)
	{
		return false;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, StopByRequestIdMethodId, requestId);
		return res;
	}


	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	stop(requestId);
	return true;
#else
	return false;
#endif
}

bool BhapticsRequest::Stop()
{
	if (!isBhapticsAvailable)
	{
		return false;
	}

#if PLATFORM_ANDROID
	if (JNIEnv* Env = FAndroidApplication::GetJavaEnv())
	{
		bool res = FJavaWrapper::CallBooleanMethod(Env, FJavaWrapper::GameActivityThis, StopAllMethodId);
		return res;
	}
	return false;
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	stopAll();
	return true;
#else
	return false;
#endif
}

void BhapticsRequest::Destroy()
{
#if PLATFORM_ANDROID
	// nothing to do
#elif PLATFORM_WINDOWS || PLATFORM_MAC
	wsClose();
#endif
}



FBhapticsRotationOption BhapticsRequest::ProjectToVest(FVector Location, UPrimitiveComponent* HitComponent, float HalfHeight) 
{
	if (HitComponent == nullptr)
	{
		return FBhapticsRotationOption(0, 0);
	}

	const FRotator InverseRotation = HitComponent->GetComponentRotation().GetInverse();
	FVector HitPoint = InverseRotation.RotateVector(Location - HitComponent->GetComponentLocation());
	FVector UpVector = FVector::UpVector;//InverseRotation.RotateVector(HitComponent->GetUpVector());
	FVector ForwardVector = FVector::ForwardVector;//InverseRotation.RotateVector(HitComponent->GetForwardVector());
	const FVector Scale = HitComponent->GetComponentScale();
	float Y_Offset;

	UpVector.Normalize();
	ForwardVector.Normalize();

	HitPoint.X = HitPoint.X / Scale.X;
	HitPoint.Y = HitPoint.Y / Scale.Y;
	HitPoint.Z = HitPoint.Z / Scale.Z;

	const float DotProduct = FVector::DotProduct(HitPoint, UpVector);

	FVector Result = HitPoint - (DotProduct * UpVector);
	Result.Normalize();

	const float A = Result.X * ForwardVector.Y - ForwardVector.X * Result.Y;
	const float B = ForwardVector.X * Result.X + Result.Y * ForwardVector.Y;

	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(A, B));

	if (HalfHeight < 0.01)
	{
		Y_Offset = 0;
	}
	else
	{
		Y_Offset = FMath::Clamp(DotProduct / (HalfHeight * 2), -0.5f, 0.5f);
	}

	return FBhapticsRotationOption(Angle, Y_Offset);
}

FBhapticsRotationOption BhapticsRequest::ProjectToVestLocation(FVector ContactLocation, FVector PlayerLocation, FRotator PlayerRotation)
{
	const FRotator InverseRotation = PlayerRotation.GetInverse();
	const FVector HitPoint = InverseRotation.RotateVector(ContactLocation - PlayerLocation);
	FVector UpVector = FVector::UpVector;//InverseRotation.RotateVector(HitComponent->GetUpVector());
	FVector ForwardVector = FVector::ForwardVector;//InverseRotation.RotateVector(HitComponent->GetForwardVector());

	UpVector.Normalize();
	ForwardVector.Normalize();

	const float DotProduct = FVector::DotProduct(HitPoint, UpVector);

	FVector Result = HitPoint - (DotProduct * UpVector);
	Result.Normalize();

	const float A = Result.X * ForwardVector.Y - ForwardVector.X * Result.Y;
	const float B = ForwardVector.X * Result.X + Result.Y * ForwardVector.Y;

	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(A, B));

	return FBhapticsRotationOption(Angle, 0);
}

FBhapticsRotationOption BhapticsRequest::CustomProjectToVest(FVector Location, UPrimitiveComponent* HitComponent, float HalfHeight, FVector UpVector, FVector ForwardVector)
{
	if (HitComponent == nullptr)
	{
		return FBhapticsRotationOption(0, 0);
	}

	const FRotator InverseRotation = HitComponent->GetComponentRotation().GetInverse();
	FVector HitPoint = InverseRotation.RotateVector(Location - HitComponent->GetComponentLocation());
	const FVector Scale = HitComponent->GetComponentScale();

	if (UpVector == FVector::ZeroVector)
	{
		UpVector = InverseRotation.RotateVector(HitComponent->GetUpVector());
	}
	else
	{
		UpVector = InverseRotation.RotateVector(UpVector);
	}

	if (ForwardVector == FVector::ZeroVector)
	{
		ForwardVector = InverseRotation.RotateVector(HitComponent->GetForwardVector());
	}
	else
	{
		ForwardVector = InverseRotation.RotateVector(ForwardVector);
	}

	UpVector.Normalize();
	ForwardVector.Normalize();

	HitPoint.X = HitPoint.X / Scale.X;
	HitPoint.Y = HitPoint.Y / Scale.Y;
	HitPoint.Z = HitPoint.Z / Scale.Z;

	const float DotProduct = FVector::DotProduct(HitPoint, UpVector);

	FVector Result = HitPoint - (DotProduct * UpVector);
	Result.Normalize();

	const float A = Result.X * ForwardVector.Y - ForwardVector.X * Result.Y + Result.Y * ForwardVector.Z - ForwardVector.Y *
		Result.Z + Result.Z * ForwardVector.X - ForwardVector.Z * Result.X;
	const float B = ForwardVector.X * Result.X + Result.Y * ForwardVector.Y + Result.Z * ForwardVector.Z;

	const float Angle = FMath::RadiansToDegrees(FMath::Atan2(A, B));

	const float Y_Offset = FMath::Clamp(DotProduct / (HalfHeight * 2), -0.5f, 0.5f);

	return FBhapticsRotationOption(Angle, Y_Offset);
}
