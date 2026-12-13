// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AutoPlaySettings.h"
#include "InputCoreTypes.h"

class APawn;
class FAutoPlayInput;
class UAutoPlayAgent;

enum class EAutoPlayStepType : uint8
{
	MoveTo,
	Wait,
	Press,
	Expect,
};

/** 手順のテキスト 1 行分。 */
struct FAutoPlayStep
{
	EAutoPlayStepType Type = EAutoPlayStepType::Wait;

	/** テキストでの行番号と元の文。ログに出すために持つ。 */
	int32 LineNumber = 0;
	FString SourceText;

	/** MoveTo: 目標の座標。 */
	FVector TargetLocation = FVector::ZeroVector;

	/** Press: 押すキー。 */
	FKey Key;

	/** Expect: 待つ状態の名前。 */
	FString ExpectedState;

	/** Wait: 待つ秒数。Expect: 制限時間。 */
	float Seconds = 0.0f;
};

enum class EAutoPlayStepStatus : uint8
{
	Running,
	Succeeded,
	Failed,
};

/** Content/Scenarios のテキストを読み、書かれた操作を上から順に実行するクラス。 */
class FAutoPlayScenarioRunner
{
public:
	/** 手順を読み込む。書き方に間違いがあれば、ログに出して false を返す。 */
	bool Load(const FString& ScenarioName, const UAutoPlayAgent* Agent, EAutoPlayInputDevice InputDevice);

	/** 今の手順を進める。Failed を返したときは、GetFailReason で理由が分かる。 */
	EAutoPlayStepStatus Tick(const UAutoPlayAgent* Agent, const APawn& PlayerPawn, FAutoPlayInput& Input, double CurrentTime);

	const FString& GetFailReason() const { return FailReason; }

	/** 実行中の手順の行番号。すべて終わっていれば 0。 */
	int32 GetCurrentLineNumber() const;

private:
	static bool ParseStep(const TArray<FString>& Tokens, const UAutoPlayAgent* Agent, EAutoPlayInputDevice InputDevice, FAutoPlayStep& OutStep);

	EAutoPlayStepStatus TickMoveTo(const FAutoPlayStep& Step, double ElapsedTime, const APawn& PlayerPawn, FAutoPlayInput& Input);
	EAutoPlayStepStatus TickPress(const FAutoPlayStep& Step, bool bIsFirstTick, FAutoPlayInput& Input);
	EAutoPlayStepStatus TickExpect(const FAutoPlayStep& Step, double ElapsedTime, const UAutoPlayAgent* Agent);

	TArray<FAutoPlayStep> Steps;
	int32 CurrentStepIndex = 0;

	/** 今の手順を始めた時刻。まだ始めていなければ未設定。 */
	TOptional<double> StepStartTime;

	FString FailReason;
};
