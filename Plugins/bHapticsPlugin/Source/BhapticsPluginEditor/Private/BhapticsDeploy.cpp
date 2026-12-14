//Copyright bHaptics Inc. All Rights Reserved 2022~

#include "BhapticsDeploy.h"

#include "BhapticsPluginEditor.h"
#include "BhapticsSDK2.h"
#include "BhapticsSettings.h"
#include "BhapticsPluginEditorSettings.h"
#include "BhapticsCPP/BhapticsCPP.h"

#include "JsonObjectConverter.h"
#include "UObject/Package.h"
#include "Misc/PackageName.h"
#include "Misc/ConfigCacheIni.h"
#if !Bhaptics_UE_VERSION_EQUALS_OR_BELOW(5,0)
#include "UObject/SavePackage.h"
#endif

#include "Async/Async.h"

#include "Framework/Application/SlateApplication.h"
#include "Widgets/SWindow.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Styling/CoreStyle.h"

#include <string>

DEFINE_LOG_CATEGORY_STATIC(LogBhaptics, Log, All);

namespace
{
	constexpr int BH_STATUS_SUCCESS     = 0;
	constexpr int BH_STATUS_NOT_CHANGED = 100;

	const TCHAR* DismissSection = TEXT("bHaptics");
	const TCHAR* DismissKey     = TEXT("DeployDismissedVersion");

	// Pure native call: no UObject/Slate access, safe on any thread.
	FString FetchDeployMessage(const FString& AppId, const FString& ApiKey, int LastVersion, int& OutStatus)
	{
		const std::string AppStr(TCHAR_TO_UTF8(*AppId));
		const std::string KeyStr(TCHAR_TO_UTF8(*ApiKey));
		OutStatus = 999;
		const char* MessagePtr = bHapticsGetHapticMessage(KeyStr.c_str(), AppStr.c_str(), LastVersion, &OutStatus);
		return FString(UTF8_TO_TCHAR(MessagePtr != nullptr ? MessagePtr : ""));
	}

	BhapticsDeploy::ECheckResult EvaluateDeploy(int Status, const FString& Body, int& OutLatestVersion)
	{
		OutLatestVersion = -1;
		if (Status == BH_STATUS_NOT_CHANGED)
		{
			return BhapticsDeploy::ECheckResult::UpToDate;
		}
		if (Status != BH_STATUS_SUCCESS)
		{
			return BhapticsDeploy::ECheckResult::Unavailable;
		}

		FBhapticsDefaultConfigMessage Parsed;
		if (!FJsonObjectConverter::JsonObjectStringToUStruct(Body, &Parsed, 0, 0)
			|| !Parsed.Status || Parsed.Message.Version <= 0)
		{
			return BhapticsDeploy::ECheckResult::Unavailable;
		}
		OutLatestVersion = Parsed.Message.Version;
		return BhapticsDeploy::ECheckResult::Stale;
	}

	// Editor-only popup. Must run on the game thread.
	void ShowDeployPopup(int Latest, int Embedded)
	{
		int Dismissed = 0;
		GConfig->GetInt(DismissSection, DismissKey, Dismissed, GEditorPerProjectIni);
		if (Dismissed >= Latest)
		{
			return;
		}

		TSharedRef<bool> bDontShowAgain = MakeShared<bool>(false);
		TSharedRef<STextBlock> ErrorText = SNew(STextBlock)
			.AutoWrapText(true)
			.ColorAndOpacity(FLinearColor::Red)
			.Visibility(EVisibility::Collapsed);

		TSharedRef<SWindow> Window = SNew(SWindow)
			.Title(FText::FromString(TEXT("bHaptics")))
			.ClientSize(FVector2D(480.f, 300.f))
			.SupportsMaximize(false)
			.SupportsMinimize(false)
			.SizingRule(ESizingRule::FixedSize);

		TWeakPtr<SWindow> WeakWindow = Window;

		Window->SetContent(
			SNew(SBorder)
			.Padding(FMargin(20.f))
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 0, 0, 8)
				[
					SNew(STextBlock)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 13))
					.Text(FText::FromString(FString::Printf(TEXT("New haptics (v%d) have been deployed."), Latest)))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text(FText::FromString(TEXT("Online: the latest version is used automatically.")))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 2)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Text(FText::FromString(FString::Printf(
						TEXT("Offline: the version bundled in this build (v%d) is used as a fallback."), Embedded)))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 6)
				[
					SNew(STextBlock).AutoWrapText(true)
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
					.Text(FText::FromString(
						TEXT("\"Online/Offline\" here means whether the bHaptics server is reachable at runtime - ")
						TEXT("it can be blocked by a firewall or a closed lab/enterprise network even with internet access.")))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[
					SNew(STextBlock).AutoWrapText(true)
					.Font(FCoreStyle::GetDefaultFontStyle("Bold", 10))
					.Text(FText::FromString(
						TEXT("Click \"Update\" to apply this version; otherwise, the fallback version will be applied.")))
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 8)
				[
					SNew(SCheckBox)
					.OnCheckStateChanged_Lambda([bDontShowAgain](ECheckBoxState State)
					{
						*bDontShowAgain = (State == ECheckBoxState::Checked);
					})
					[
						SNew(STextBlock).Text(FText::FromString(
							FString::Printf(TEXT("Don't show this again for v%d"), Latest)))
					]
				]
				+ SVerticalBox::Slot().AutoHeight().Padding(0, 4)
				[
					ErrorText
				]
				+ SVerticalBox::Slot().FillHeight(1.f)
				[
					SNullWidget::NullWidget
				]
				+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Right)
				[
					SNew(SHorizontalBox)
					+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
					[
						SNew(SButton)
						.Text(FText::FromString(TEXT("Later")))
						.OnClicked_Lambda([WeakWindow]() -> FReply
						{
							if (TSharedPtr<SWindow> W = WeakWindow.Pin())
							{
								W->RequestDestroyWindow();
							}
							return FReply::Handled();
						})
					]
					+ SHorizontalBox::Slot().AutoWidth().Padding(4, 0)
					[
						SNew(SButton)
						.Text(FText::FromString(TEXT("Update (recommended)")))
						.OnClicked_Lambda([WeakWindow, ErrorText]() -> FReply
						{
							const int Result = BhapticsDeploy::RefreshDeployAsset();
							if (Result == 0 || Result == 1)
							{
								if (TSharedPtr<SWindow> W = WeakWindow.Pin())
								{
									W->RequestDestroyWindow();
								}
							}
							else
							{
								ErrorText->SetText(FText::FromString(
									TEXT("Update failed. See the Output Log for details.")));
								ErrorText->SetVisibility(EVisibility::Visible);
							}
							return FReply::Handled();
						})
					]
				]
			]
		);

		Window->SetOnWindowClosed(FOnWindowClosed::CreateLambda(
			[bDontShowAgain, Latest](const TSharedRef<SWindow>&)
			{
				if (*bDontShowAgain)
				{
					GConfig->SetInt(DismissSection, DismissKey, Latest, GEditorPerProjectIni);
					GConfig->Flush(false, GEditorPerProjectIni);
				}
			}));

		FSlateApplication::Get().AddWindow(Window);
	}

	// Game thread: logs the warning and, in the editor, shows the popup.
	void ReportIfStale(const FString& Phase, int Status, const FString& Body, int Embedded, bool bShowPopup)
	{
		int Latest = -1;
		if (EvaluateDeploy(Status, Body, Latest) != BhapticsDeploy::ECheckResult::Stale)
		{
			return;
		}

		UE_LOG(LogBhaptics, Warning,
			TEXT("[bHaptics] %s: New haptics (v%d) have been deployed. ")
			TEXT("Online: the latest version is used automatically. ")
			TEXT("Offline: the version bundled in this build (v%d) is used as a fallback. ")
			TEXT("(\"Online/Offline\" here means whether the bHaptics server is reachable at runtime - ")
			TEXT("it can be blocked by a firewall or a closed lab/enterprise network even with internet access.) ")
			TEXT("Press 'Update bHaptics' in the bHaptics settings and commit before shipping to bundle the latest."),
			*Phase, Latest, Embedded);

		if (bShowPopup && GIsEditor && !IsRunningCommandlet() && FSlateApplication::IsInitialized())
		{
			ShowDeployPopup(Latest, Embedded);
		}
	}
}

bool BhapticsDeploy::SaveSettingsPackage(UPackage* Package, UBhapticsSettings* Settings, const FString& PackageFileName)
{
#if Bhaptics_UE_VERSION_EQUALS_OR_BELOW(5,0)
	return UPackage::SavePackage(
		Package, Settings,
		EObjectFlags::RF_Public | EObjectFlags::RF_Standalone,
		*PackageFileName, GError, nullptr, true, true, SAVE_NoError);
#else
	FSavePackageArgs SaveArgs;
	SaveArgs.TopLevelFlags = EObjectFlags::RF_Public | EObjectFlags::RF_Standalone;
	SaveArgs.Error = GError;
	SaveArgs.bForceByteSwapping = true;
	SaveArgs.bWarnOfLongFilename = true;
	SaveArgs.SaveFlags = SAVE_NoError;
	return UPackage::SavePackage(Package, Settings, *PackageFileName, SaveArgs);
#endif
}

int BhapticsDeploy::RefreshDeployAsset()
{
	UBhapticsSettings* Setting = UBhapticsSDK2::TryLoadBhapticsConfig();
	if (Setting == nullptr || Setting->AppId.IsEmpty() || Setting->ApiKey.IsEmpty())
	{
		UE_LOG(LogBhaptics, Warning, TEXT("[bHaptics] Refresh: BhapticsSettings not linked; skip."));
		return -1;
	}

	int Status = 999;
	const FString Body = FetchDeployMessage(Setting->AppId, Setting->ApiKey, Setting->LastDeployVersion, Status);

	if (Status == BH_STATUS_NOT_CHANGED)
	{
		UE_LOG(LogBhaptics, Log, TEXT("[bHaptics] Refresh: already latest (v%d)."), Setting->LastDeployVersion);
		return 1;
	}
	if (Status != BH_STATUS_SUCCESS)
	{
		UE_LOG(LogBhaptics, Warning, TEXT("[bHaptics] Refresh: skipped (status=%d); kept embedded v%d."),
			Status, Setting->LastDeployVersion);
		return 2;
	}

	FBhapticsDefaultConfigMessage Parsed;
	if (!FJsonObjectConverter::JsonObjectStringToUStruct(Body, &Parsed, 0, 0)
		|| !Parsed.Status || Parsed.Message.Version <= 0)
	{
		UE_LOG(LogBhaptics, Warning, TEXT("[bHaptics] Refresh: parse failed; kept embedded v%d."), Setting->LastDeployVersion);
		return 2;
	}

	Setting->DefaultConfig     = Body;
	Setting->LastDeployVersion = Parsed.Message.Version;
	Setting->AppName           = Parsed.Message.Name;
	Setting->AutoLaunchPlayer  = Parsed.Message.AutoLaunchPlayer;

	// Refresh the event list too, matching the 'Update bHaptics' button.
	const std::string MapApp(TCHAR_TO_UTF8(*Setting->AppId));
	const std::string MapKey(TCHAR_TO_UTF8(*Setting->ApiKey));
	int MapStatus = 999;
	const char* MappingsPtr = bHapticsGetHapticMappings(MapKey.c_str(), MapApp.c_str(), -1, &MapStatus);
	const FString MappingsBody = UTF8_TO_TCHAR(MappingsPtr != nullptr ? MappingsPtr : "");
	FBhapticsEventListMessage Mappings;
	if (MapStatus == BH_STATUS_SUCCESS
		&& FJsonObjectConverter::JsonObjectStringToUStruct(MappingsBody, &Mappings, 0, 0)
		&& Mappings.Status)
	{
		Setting->EventList = Mappings.Message;
	}
	else
	{
		UE_LOG(LogBhaptics, Warning, TEXT("[bHaptics] Refresh: event list fetch failed (status=%d); kept existing events."), MapStatus);
	}

	UPackage* Package = Setting->GetOutermost();
	Package->MarkPackageDirty();
	const FString PackageFileName = FPackageName::LongPackageNameToFilename(
		Package->GetName(), FPackageName::GetAssetPackageExtension());
	SaveSettingsPackage(Package, Setting, PackageFileName);

	UE_LOG(LogBhaptics, Log, TEXT("[bHaptics] Refresh: deploy updated -> v%d. Commit the change to ship it."), Setting->LastDeployVersion);
	return 0;
}

BhapticsDeploy::ECheckResult BhapticsDeploy::CheckDeployUpToDate(int& OutEmbeddedVersion, int& OutLatestVersion)
{
	OutEmbeddedVersion = -1;
	OutLatestVersion   = -1;

	UBhapticsSettings* Setting = UBhapticsSDK2::TryLoadBhapticsConfig();
	if (Setting == nullptr || Setting->AppId.IsEmpty() || Setting->ApiKey.IsEmpty())
	{
		return ECheckResult::Unavailable;
	}
	OutEmbeddedVersion = Setting->LastDeployVersion;

	int Status = 999;
	const FString Body = FetchDeployMessage(Setting->AppId, Setting->ApiKey, Setting->LastDeployVersion, Status);
	return EvaluateDeploy(Status, Body, OutLatestVersion);
}

void BhapticsDeploy::WarnIfStale(const FString& Phase)
{
	UBhapticsSettings* Setting = UBhapticsSDK2::TryLoadBhapticsConfig();
	if (Setting == nullptr || Setting->AppId.IsEmpty() || Setting->ApiKey.IsEmpty())
	{
		return;
	}

	const int Embedded   = Setting->LastDeployVersion;
	const FString AppId  = Setting->AppId;
	const FString ApiKey = Setting->ApiKey;

	// Interactive editor: run the blocking fetch off the game thread, marshal the result back for the popup.
	if (GIsEditor && !IsRunningCommandlet() && FSlateApplication::IsInitialized())
	{
		Async(EAsyncExecution::Thread, [Phase, AppId, ApiKey, Embedded]()
		{
			int Status = 999;
			const FString Body = FetchDeployMessage(AppId, ApiKey, Embedded, Status);
			AsyncTask(ENamedThreads::GameThread, [Phase, Status, Body, Embedded]()
			{
				ReportIfStale(Phase, Status, Body, Embedded, /*bShowPopup=*/true);
			});
		});
	}
	else
	{
		int Status = 999;
		const FString Body = FetchDeployMessage(AppId, ApiKey, Embedded, Status);
		ReportIfStale(Phase, Status, Body, Embedded, /*bShowPopup=*/false);
	}
}

int32 UBhapticsRefreshDeployCommandlet::Main(const FString& /*Params*/)
{
	BhapticsDeploy::RefreshDeployAsset();
	return 0;
}
