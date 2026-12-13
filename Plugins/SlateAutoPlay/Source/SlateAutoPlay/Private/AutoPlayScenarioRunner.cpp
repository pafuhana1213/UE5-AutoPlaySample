// Copyright (c) 2026 pafuhana1213. MIT License.

#include "AutoPlayScenarioRunner.h"

#include "AutoPlayAgent.h"
#include "AutoPlayInput.h"
#include "AutoPlayLog.h"
#include "GameFramework/Pawn.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace UE::SlateAutoPlay::Private
{
	/** MoveTo で、着いたとみなす距離（cm）。 */
	static constexpr float MoveAcceptanceRadius = 50.0f;

	/** MoveTo の制限時間（秒）。 */
	static constexpr double MoveTimeout = 5.0;

	static bool ParseNumber(const FString& Text, double& OutValue)
	{
		OutValue = FCString::Atod(*Text);
		return Text.IsNumeric();
	}

	static bool ParseSeconds(const FString& Text, float& OutSeconds)
	{
		OutSeconds = FCString::Atof(*Text);
		return Text.IsNumeric() && OutSeconds >= 0.0f;
	}
}

bool FAutoPlayScenarioRunner::Load(const FString& ScenarioName, const UAutoPlayAgent* Agent, EAutoPlayInputDevice InputDevice)
{
	Steps.Reset();
	CurrentStepIndex = 0;
	StepStartTime.Reset();
	FailReason.Reset();

	const FString FilePath = FPaths::ProjectContentDir() / TEXT("Scenarios") / (ScenarioName + TEXT(".txt"));
	TArray<FString> Lines;
	if (!FFileHelper::LoadFileToStringArray(Lines, *FilePath))
	{
		UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=ScenarioNotFound Value=%s"), *ScenarioName);
		return false;
	}

	for (int32 LineIndex = 0; LineIndex < Lines.Num(); ++LineIndex)
	{
		const FString Line = Lines[LineIndex].TrimStartAndEnd();
		if (Line.IsEmpty() || Line.StartsWith(TEXT("#")))
		{
			continue;
		}

		TArray<FString> Tokens;
		Line.ParseIntoArrayWS(Tokens);

		FAutoPlayStep Step;
		Step.LineNumber = LineIndex + 1;
		Step.SourceText = Line;

		if (!ParseStep(Tokens, Agent, InputDevice, Step))
		{
			UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=BadStep Line=%d Command=\"%s\""), Step.LineNumber, *Line);
			return false;
		}

		Steps.Add(MoveTemp(Step));
	}

	// 空のファイルを「すべて成功した」と扱わないようにする。
	if (Steps.IsEmpty())
	{
		UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=EmptyScenario Value=%s"), *ScenarioName);
		return false;
	}

	return true;
}

bool FAutoPlayScenarioRunner::ParseStep(const TArray<FString>& Tokens, const UAutoPlayAgent* Agent, EAutoPlayInputDevice InputDevice, FAutoPlayStep& OutStep)
{
	using namespace UE::SlateAutoPlay::Private;

	const FString& Command = Tokens[0];
	const int32 NumArguments = Tokens.Num() - 1;

	if (Command == TEXT("MoveTo") && NumArguments == 2)
	{
		OutStep.Type = EAutoPlayStepType::MoveTo;
		return ParseNumber(Tokens[1], OutStep.TargetLocation.X) && ParseNumber(Tokens[2], OutStep.TargetLocation.Y);
	}

	if (Command == TEXT("Wait") && NumArguments == 1)
	{
		OutStep.Type = EAutoPlayStepType::Wait;
		return ParseSeconds(Tokens[1], OutStep.Seconds);
	}

	if (Command == TEXT("Press") && NumArguments == 1)
	{
		OutStep.Type = EAutoPlayStepType::Press;

		// 設定に無い名前は、Gamepad_FaceButton_Right のようなキーの名前として扱う。
		const FName ActionOrKeyName(*Tokens[1]);
		OutStep.Key = GetDefault<UAutoPlaySettings>()->FindActionKey(ActionOrKeyName, InputDevice);
		if (!OutStep.Key.IsValid())
		{
			OutStep.Key = FKey(ActionOrKeyName);
		}

		return OutStep.Key.IsValid();
	}

	if (Command == TEXT("Expect") && NumArguments == 2)
	{
		// 状態を教えるクラスが無いと、確かめようがない。
		if (!Agent)
		{
			UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=AgentRequired Command=Expect"));
			return false;
		}

		OutStep.Type = EAutoPlayStepType::Expect;
		OutStep.ExpectedState = Tokens[1];
		return Agent->IsKnownState(OutStep.ExpectedState) && ParseSeconds(Tokens[2], OutStep.Seconds);
	}

	return false;
}

EAutoPlayStepStatus FAutoPlayScenarioRunner::Tick(const UAutoPlayAgent* Agent, const APawn& PlayerPawn, FAutoPlayInput& Input, double CurrentTime)
{
	if (!Steps.IsValidIndex(CurrentStepIndex))
	{
		return EAutoPlayStepStatus::Succeeded;
	}

	const FAutoPlayStep& Step = Steps[CurrentStepIndex];
	const bool bIsFirstTick = !StepStartTime.IsSet();
	if (bIsFirstTick)
	{
		StepStartTime = CurrentTime;
		UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Step Line=%d Command=\"%s\""), Step.LineNumber, *Step.SourceText);
	}

	const double ElapsedTime = CurrentTime - StepStartTime.GetValue();
	EAutoPlayStepStatus Status = EAutoPlayStepStatus::Running;
	switch (Step.Type)
	{
	case EAutoPlayStepType::MoveTo:
		Status = TickMoveTo(Step, ElapsedTime, PlayerPawn, Input);
		break;

	case EAutoPlayStepType::Wait:
		Status = ElapsedTime >= Step.Seconds ? EAutoPlayStepStatus::Succeeded : EAutoPlayStepStatus::Running;
		break;

	case EAutoPlayStepType::Press:
		Status = TickPress(Step, bIsFirstTick, Input);
		break;

	case EAutoPlayStepType::Expect:
		Status = TickExpect(Step, ElapsedTime, Agent);
		break;

	default:
		checkNoEntry();
		break;
	}

	if (Status != EAutoPlayStepStatus::Succeeded)
	{
		return Status;
	}

	++CurrentStepIndex;
	StepStartTime.Reset();
	return Steps.IsValidIndex(CurrentStepIndex) ? EAutoPlayStepStatus::Running : EAutoPlayStepStatus::Succeeded;
}

int32 FAutoPlayScenarioRunner::GetCurrentLineNumber() const
{
	return Steps.IsValidIndex(CurrentStepIndex) ? Steps[CurrentStepIndex].LineNumber : 0;
}

EAutoPlayStepStatus FAutoPlayScenarioRunner::TickMoveTo(const FAutoPlayStep& Step, double ElapsedTime, const APawn& PlayerPawn, FAutoPlayInput& Input)
{
	using namespace UE::SlateAutoPlay::Private;

	const FVector ToTarget = Step.TargetLocation - PlayerPawn.GetActorLocation();
	if (ToTarget.Size2D() <= MoveAcceptanceRadius)
	{
		Input.StopMovement();
		return EAutoPlayStepStatus::Succeeded;
	}

	if (ElapsedTime >= MoveTimeout)
	{
		FailReason = TEXT("MoveTimeout");
		return EAutoPlayStepStatus::Failed;
	}

	Input.MoveToward(ToTarget, MoveAcceptanceRadius);
	return EAutoPlayStepStatus::Running;
}

EAutoPlayStepStatus FAutoPlayScenarioRunner::TickPress(const FAutoPlayStep& Step, bool bIsFirstTick, FAutoPlayInput& Input)
{
	if (bIsFirstTick)
	{
		Input.PressKey(Step.Key);
	}

	// キーを離すのは FAutoPlayInput::Tick の役目なので、ここでは離れるまで待つだけ。
	return Input.IsKeyHeld(Step.Key) ? EAutoPlayStepStatus::Running : EAutoPlayStepStatus::Succeeded;
}

EAutoPlayStepStatus FAutoPlayScenarioRunner::TickExpect(const FAutoPlayStep& Step, double ElapsedTime, const UAutoPlayAgent* Agent)
{
	if (Agent && Agent->GetStateName() == Step.ExpectedState)
	{
		return EAutoPlayStepStatus::Succeeded;
	}

	if (ElapsedTime >= Step.Seconds)
	{
		FailReason = TEXT("ExpectFailed");
		return EAutoPlayStepStatus::Failed;
	}

	return EAutoPlayStepStatus::Running;
}
