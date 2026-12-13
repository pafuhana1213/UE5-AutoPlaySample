// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AutoPlayAgent.h"
#include "AutoPlayInput.h"
#include "Subsystems/WorldSubsystem.h"
#include "AutoPlaySubsystem.generated.h"

class APawn;
class FAutoPlayScenarioRunner;

/** 自動プレイの遊ばせ方。 */
UENUM()
enum class EAutoPlayMode : uint8
{
	/** UAutoPlayAgent に書いた規則で、今の状態を見て操作を決める。 */
	Rules,

	/** テキストに書いた手順を、上から順に実行する。 */
	Steps,
};

/** AutoPlay.Start の引数。 */
struct FAutoPlayStartParams
{
	EAutoPlayMode Mode = EAutoPlayMode::Rules;
	EAutoPlayInputDevice InputDevice = EAutoPlayInputDevice::Gamepad;

	/** 手順方式で使う、Content/Scenarios のファイル名（拡張子なし）。 */
	FString ScenarioName;

	/** 全体の制限時間（秒）。 */
	float TimeoutSeconds = 60.0f;

	/** 終わったらゲームを閉じるか。 */
	bool bQuitWhenFinished = false;
};

/**
 * 自動プレイの開始から終了までを受け持つサブシステム。
 * コンソールコマンドの AutoPlay.Start で始め、AutoPlay.Stop で止める。
 */
UCLASS()
class SLATEAUTOPLAY_API UAutoPlaySubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	//~ Begin USubsystem Interface
	virtual void Deinitialize() override;
	//~ End USubsystem Interface

	//~ Begin FTickableGameObject Interface
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

	/** ポーズで止まってしまったときも、全体の制限時間で終われるようにする。 */
	virtual bool IsTickableWhenPaused() const override { return true; }
	//~ End FTickableGameObject Interface

	void Start(const FAutoPlayStartParams& Params);
	void Stop();

	/** 結果をログに出して終わる。LineNumber は、手順方式で失敗した行。 */
	void Finish(EAutoPlayResult Result, const FString& Reason = TEXT("None"), int32 LineNumber = 0);

	/** その瞬間の状況を、1 行のログに出す。 */
	void LogSituation(const FString& Cause);

protected:
	//~ Begin UWorldSubsystem Interface
	virtual bool DoesSupportWorldType(const EWorldType::Type WorldType) const override;
	//~ End UWorldSubsystem Interface

private:
	/** 選んだ方式で遊べる準備をする。足りないものがあれば、ログに出して false を返す。 */
	bool PrepareToPlay();

	void TickScenario(const APawn& PlayerPawn);

	/** 状態が変わったときと、一定の時間がたったときに、状況をログに出す。 */
	void UpdateSituationLog();

	UPROPERTY(Transient)
	TObjectPtr<UAutoPlayAgent> Agent;

	TSharedPtr<FAutoPlayScenarioRunner> ScenarioRunner;
	FAutoPlayInput Input;
	FAutoPlayStartParams ActiveParams;

	bool bIsPlaying = false;
	bool bHasLoggedStart = false;
	FString LastStateName;

	// どちらも実時間。ゲーム内の時間が止まっても進む。
	double StartTime = 0.0;
	double LastSituationLogTime = 0.0;
};
