// Copyright (c) 2026 pafuhana1213. MIT License.

#include "AutoPlaySubsystem.h"

#include "AutoPlayAgent.h"
#include "AutoPlayLog.h"
#include "AutoPlaySettings.h"
#include "AutoPlayScenarioRunner.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Widgets/SWidget.h"

namespace UE::SlateAutoPlay::Private
{
	/** 何も起きていない間も、この間隔（秒）で状況をログに出す。 */
	static constexpr double SituationLogInterval = 1.0;

	template <typename EnumType>
	static bool ParseEnum(const FString& Text, EnumType& OutValue)
	{
		const int64 Value = StaticEnum<EnumType>()->GetValueByNameString(Text);
		if (Value == INDEX_NONE)
		{
			return false;
		}

		OutValue = static_cast<EnumType>(Value);
		return true;
	}

	template <typename EnumType>
	static FString EnumToString(EnumType Value)
	{
		return StaticEnum<EnumType>()->GetNameStringByValue(static_cast<int64>(Value));
	}

	static bool ParseStartParam(const FString& Name, const FString& Value, FAutoPlayStartParams& OutParams)
	{
		if (Name == TEXT("Mode"))
		{
			return ParseEnum(Value, OutParams.Mode);
		}

		if (Name == TEXT("Scenario"))
		{
			// Content/Scenarios の外を指せないように、ファイル名だけを受け付ける。
			OutParams.ScenarioName = Value;
			return !Value.IsEmpty() && !Value.Contains(TEXT("/")) && !Value.Contains(TEXT("\\")) && !Value.Contains(TEXT("."));
		}

		if (Name == TEXT("Input"))
		{
			return ParseEnum(Value, OutParams.InputDevice);
		}

		if (Name == TEXT("TimeoutSec"))
		{
			OutParams.TimeoutSeconds = FCString::Atof(*Value);
			return Value.IsNumeric() && OutParams.TimeoutSeconds > 0.0f;
		}

		if (Name == TEXT("Quit"))
		{
			OutParams.bQuitWhenFinished = Value == TEXT("1");
			return Value == TEXT("0") || Value == TEXT("1");
		}

		return false;
	}

	/** 「名前=値」の引数を読む。知らない名前や値があれば、ログに出して false を返す。 */
	static bool ParseStartParams(const TArray<FString>& Args, FAutoPlayStartParams& OutParams)
	{
		for (const FString& Arg : Args)
		{
			FString Name;
			FString Value;
			if (!Arg.Split(TEXT("="), &Name, &Value) || !ParseStartParam(Name, Value, OutParams))
			{
				UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=BadArgument Value=%s"), *Arg);
				return false;
			}
		}

		if (OutParams.Mode == EAutoPlayMode::Steps && OutParams.ScenarioName.IsEmpty())
		{
			UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=ScenarioRequired"));
			return false;
		}

		return true;
	}

	static FAutoConsoleCommandWithWorldAndArgs StartCommand(
		TEXT("AutoPlay.Start"),
		TEXT("Starts auto play. Usage: AutoPlay.Start [Mode=Rules|Steps] [Scenario=FileName] [Input=Gamepad|Keyboard] [TimeoutSec=60] [Quit=0|1]"),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			UAutoPlaySubsystem* Subsystem = UWorld::GetSubsystem<UAutoPlaySubsystem>(World);
			if (!Subsystem)
			{
				return;
			}

			FAutoPlayStartParams Params;
			if (!ParseStartParams(Args, Params))
			{
				// 結果を待っているスクリプトに、始まらなかったことを伝える。
				UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Result=Fail Reason=BadArgument"));
				return;
			}

			Subsystem->Start(Params);
		}));

	static FAutoConsoleCommandWithWorldAndArgs StopCommand(
		TEXT("AutoPlay.Stop"),
		TEXT("Stops auto play."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (UAutoPlaySubsystem* Subsystem = UWorld::GetSubsystem<UAutoPlaySubsystem>(World))
			{
				Subsystem->Stop();
			}
		}));
}

bool UAutoPlaySubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UAutoPlaySubsystem::Deinitialize()
{
	Stop();
	ScenarioRunner.Reset();

	Super::Deinitialize();
}

TStatId UAutoPlaySubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UAutoPlaySubsystem, STATGROUP_Tickables);
}

void UAutoPlaySubsystem::Start(const FAutoPlayStartParams& Params)
{
	Stop();

	ActiveParams = Params;
	bIsPlaying = true;
	bHasLoggedStart = false;
	LastStateName.Reset();
	StartTime = FPlatformTime::Seconds();

	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Start Mode=%s Input=%s"),
		*UE::SlateAutoPlay::Private::EnumToString(Params.Mode),
		*UE::SlateAutoPlay::Private::EnumToString(Params.InputDevice));

	if (!PrepareToPlay())
	{
		Finish(EAutoPlayResult::Fail, TEXT("StartFailed"));
		return;
	}

	// コンソールなどにフォーカスが残っていると、入力がゲームに届かない。
	if (FSlateApplication::IsInitialized())
	{
		FSlateApplication::Get().SetAllUserFocusToGameViewport();
	}
}

bool UAutoPlaySubsystem::PrepareToPlay()
{
	Input.SetInputDevice(ActiveParams.InputDevice);

	UClass* AgentClass = GetDefault<UAutoPlaySettings>()->AgentClass.LoadSynchronous();
	Agent = AgentClass ? NewObject<UAutoPlayAgent>(this, AgentClass) : nullptr;

	if (ActiveParams.Mode == EAutoPlayMode::Steps)
	{
		ScenarioRunner = MakeShared<FAutoPlayScenarioRunner>();
		return ScenarioRunner->Load(ActiveParams.ScenarioName, Agent, ActiveParams.InputDevice);
	}

	if (!Agent)
	{
		UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=AgentRequired Mode=Rules"));
		return false;
	}

	return true;
}

void UAutoPlaySubsystem::Stop()
{
	bIsPlaying = false;
	Input.ReleaseAll();
}

void UAutoPlaySubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	if (!bIsPlaying)
	{
		return;
	}

	// 手順や短押しの時間は、ゲーム内の時間で数える。読み込みなどで画面が止まっている間を、数えないようにするため。
	Input.Tick(GetWorld()->GetTimeSeconds());

	if (FPlatformTime::Seconds() - StartTime > ActiveParams.TimeoutSeconds)
	{
		Finish(EAutoPlayResult::Fail, TEXT("Timeout"), ActiveParams.Mode == EAutoPlayMode::Steps ? ScenarioRunner->GetCurrentLineNumber() : 0);
		return;
	}

	APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	if (!PlayerPawn)
	{
		return;
	}

	Input.SetPlayerController(PlayerController);
	UpdateSituationLog();

	if (ActiveParams.Mode == EAutoPlayMode::Steps)
	{
		TickScenario(*PlayerPawn);
	}
	else
	{
		Agent->TickRules(Input);
	}
}

void UAutoPlaySubsystem::TickScenario(const APawn& PlayerPawn)
{
	switch (ScenarioRunner->Tick(Agent, PlayerPawn, Input, GetWorld()->GetTimeSeconds()))
	{
	case EAutoPlayStepStatus::Succeeded:
		Finish(EAutoPlayResult::Clear);
		break;

	case EAutoPlayStepStatus::Failed:
		Finish(EAutoPlayResult::Fail, ScenarioRunner->GetFailReason(), ScenarioRunner->GetCurrentLineNumber());
		break;

	default:
		break;
	}
}

void UAutoPlaySubsystem::Finish(EAutoPlayResult Result, const FString& Reason, int32 LineNumber)
{
	if (!bIsPlaying)
	{
		return;
	}

	if (Result == EAutoPlayResult::Fail)
	{
		LogSituation(TEXT("Fail"));
	}

	Stop();

	const FString LineText = LineNumber > 0 ? FString::Printf(TEXT(" Line=%d"), LineNumber) : FString();
	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Result=%s Reason=%s Seconds=%.2f Problems=%d%s"),
		*UE::SlateAutoPlay::Private::EnumToString(Result),
		*Reason,
		FPlatformTime::Seconds() - StartTime,
		Agent ? Agent->GetNumProblems() : 0,
		*LineText);

	if (ActiveParams.bQuitWhenFinished)
	{
		// エディタでは再生を止め、パッケージではゲームを閉じる。終了コードは失敗でも 0 なので、成否は Result の行で伝える。
		UKismetSystemLibrary::QuitGame(this, nullptr, EQuitPreference::Quit, false);
	}
}

void UAutoPlaySubsystem::UpdateSituationLog()
{
	const FString StateName = Agent ? Agent->GetStateName() : FString();
	const bool bStateChanged = StateName != LastStateName;
	if (bStateChanged)
	{
		LastStateName = StateName;
		UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] State=%s"), *StateName);
	}

	if (!bHasLoggedStart)
	{
		bHasLoggedStart = true;
		LogSituation(TEXT("Start"));
	}
	else if (bStateChanged)
	{
		LogSituation(TEXT("State"));
	}
	else if (FPlatformTime::Seconds() - LastSituationLogTime >= UE::SlateAutoPlay::Private::SituationLogInterval)
	{
		LogSituation(TEXT("Interval"));
	}
}

void UAutoPlaySubsystem::LogSituation(const FString& Cause)
{
	LastSituationLogTime = FPlatformTime::Seconds();

	const FString StateName = Agent ? Agent->GetStateName() : FString();
	FString Situation = FString::Printf(TEXT("Cause=%s State=%s"), *Cause, StateName.IsEmpty() ? TEXT("none") : *StateName);

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr)
	{
		const FIntVector Location(PlayerPawn->GetActorLocation().GridSnap(1.0));
		Situation += FString::Printf(TEXT(" Pos=(%d,%d,%d) Speed=%d"), Location.X, Location.Y, Location.Z, FMath::RoundToInt32(PlayerPawn->GetVelocity().Size2D()));
	}
	else
	{
		Situation += TEXT(" Pos=none Speed=0");
	}

	TSharedPtr<SWidget> FocusedWidget;
	if (FSlateApplication::IsInitialized())
	{
		FocusedWidget = FSlateApplication::Get().GetUserFocusedWidget(0);
	}
	Situation += FString::Printf(TEXT(" Focus=%s"), FocusedWidget.IsValid() ? *FocusedWidget->GetTypeAsString() : TEXT("none"));

	const FString GameSituation = Agent ? Agent->DescribeSituation() : FString();
	if (!GameSituation.IsEmpty())
	{
		Situation += TEXT(" ") + GameSituation;
	}

	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Situation %s"), *Situation);
}
