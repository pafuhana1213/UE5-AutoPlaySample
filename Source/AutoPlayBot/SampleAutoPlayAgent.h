// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AutoPlayAgent.h"
#include "SampleGameMode.h"
#include "SampleAutoPlayAgent.generated.h"

class ASampleCharacter;

/** サンプルゲームの状態と、規則方式での遊び方を書いたクラス。 */
UCLASS()
class AUTOPLAYBOT_API USampleAutoPlayAgent : public UAutoPlayAgent
{
	GENERATED_BODY()

public:
	//~ Begin UAutoPlayAgent Interface
	virtual FString GetStateName() const override;
	virtual bool IsKnownState(const FString& StateName) const override;
	virtual FString DescribeSituation() const override;
	virtual void TickRules(FAutoPlayInput& Input) override;
	//~ End UAutoPlayAgent Interface

private:
	void TickMoveToGoal(FAutoPlayInput& Input, const FVector& ToGoal);
	void TickWait(FAutoPlayInput& Input, const FVector& ToGoal);
	void TickJump(FAutoPlayInput& Input, const ASampleCharacter& Character);
	void PressJump(FAutoPlayInput& Input, const FString& Reason);

	ASampleGameMode* GetGameMode() const;

	ESampleState LastState = ESampleState::MoveToGoal;

	/** 最初のフレームでも「変わった」と分かるように、実際には無い 0 回目から始める。 */
	int32 LastRound = 0;

	/** これまでで円に一番近づいた距離と、その時刻。引っかかって進めないことを見つけるのに使う。 */
	float ClosestDistance = 0.0f;
	double LastProgressTime = 0.0;

	int32 NumJumpPresses = 0;
	bool bHasJumped = false;
};
