// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "AutoPlayAgent.generated.h"

class APawn;
class FAutoPlayInput;
class UAutoPlaySubsystem;

/** 自動プレイの結果。名前がそのままログの Result= に出る。 */
UENUM()
enum class EAutoPlayResult : uint8
{
	Clear,
	Fail,
};

/**
 * ゲームの状態を自動プレイに教えるクラス。ゲームごとに継承して使う。
 * 規則方式で遊ばせるときは、TickRules に「この状態なら、この操作をする」という規則を書く。
 * 自動プレイを始めるたびに作り直されるので、前回の値を戻す処理は要らない。
 */
UCLASS(Abstract)
class SLATEAUTOPLAY_API UAutoPlayAgent : public UObject
{
	GENERATED_BODY()

public:
	/** 今のゲームの状態の名前。手順の Expect と、ログの State= で使う。 */
	virtual FString GetStateName() const;

	/** 状態の名前として正しいか。手順の Expect の打ち間違いを、始める前に見つけるために使う。 */
	virtual bool IsKnownState(const FString& StateName) const;

	/**
	 * ログの Situation 行に足す、ゲーム固有の状況。「名前=値」を空白で区切って返す。
	 * 失敗したときに、原因になりそうな値を入れておく。
	 */
	virtual FString DescribeSituation() const;

	/** 規則方式の間、毎フレーム呼ばれる。最後まで遊んだら Finish を呼ぶこと。 */
	virtual void TickRules(FAutoPlayInput& Input);

	int32 GetNumProblems() const { return NumProblems; }

protected:
	/** 自動プレイを終える。Fail のときは、Reason に理由を書く。 */
	void Finish(EAutoPlayResult Result, const FString& Reason = TEXT("None"));

	/** おかしな動きを見つけたことを記録する。自動プレイは続ける。 */
	void ReportProblem(const FString& Type, const FString& Detail);

	/** 選んだ行動とその理由を記録する。毎フレーム呼んでも、変わったときだけログに出る。 */
	void LogDecision(const FString& Action, const FString& Reason);

	APawn* GetPlayerPawn() const;

private:
	UAutoPlaySubsystem* GetAutoPlaySubsystem() const;

	int32 NumProblems = 0;
	FString LastAction;
	FString LastReason;
};
