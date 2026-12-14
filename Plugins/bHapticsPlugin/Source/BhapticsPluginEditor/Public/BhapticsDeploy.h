//Copyright bHaptics Inc. All Rights Reserved 2022~

#pragma once

#include "CoreMinimal.h"
#include "Commandlets/Commandlet.h"
#include "BhapticsDeploy.generated.h"

class UPackage;
class UBhapticsSettings;

namespace BhapticsDeploy
{
	enum class ECheckResult : uint8 { Stale, UpToDate, Unavailable };

	BHAPTICSPLUGINEDITOR_API int RefreshDeployAsset();
	BHAPTICSPLUGINEDITOR_API ECheckResult CheckDeployUpToDate(int& OutEmbeddedVersion, int& OutLatestVersion);
	BHAPTICSPLUGINEDITOR_API void WarnIfStale(const FString& Phase);

	BHAPTICSPLUGINEDITOR_API bool SaveSettingsPackage(UPackage* Package, UBhapticsSettings* Settings, const FString& PackageFileName);
}

UCLASS()
class UBhapticsRefreshDeployCommandlet : public UCommandlet
{
	GENERATED_BODY()

public:
	virtual int32 Main(const FString& Params) override;
};
