// Copyright (c) 2026 pafuhana1213. MIT License.

#include "SampleAutoPlayAgent.h"

#include "AutoPlayInput.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "SampleCharacter.h"

namespace UE::AutoPlayBot::Private
{
	static const FName JumpActionName(TEXT("Jump"));

	/** 円のこの割合まで入ったら止まる。縁で止まると、少しのずれで外に出てしまうため。 */
	static constexpr float StopRadius = ASampleGameMode::GoalRadius * 0.5f;

	/** この時間（秒）円に近づけなければ、引っかかったとみなす。 */
	static constexpr double StuckTimeout = 3.0;

	/** 近づいたとみなす、最小の距離（cm）。 */
	static constexpr float MinProgressDistance = 10.0f;

	/** ボタンを押してから、跳ぶのを待つ時間（秒）。 */
	static constexpr double JumpResponseTimeout = 1.0;

	static constexpr int32 MaxJumpPresses = 2;
}

FString USampleAutoPlayAgent::GetStateName() const
{
	const ASampleGameMode* GameMode = GetGameMode();
	return GameMode ? StaticEnum<ESampleState>()->GetNameStringByValue(static_cast<int64>(GameMode->GetState())) : FString();
}

bool USampleAutoPlayAgent::IsKnownState(const FString& StateName) const
{
	return StaticEnum<ESampleState>()->GetValueByNameString(StateName) != INDEX_NONE;
}

FString USampleAutoPlayAgent::DescribeSituation() const
{
	const ASampleGameMode* GameMode = GetGameMode();
	const ASampleCharacter* Character = Cast<ASampleCharacter>(GetPlayerPawn());
	if (!GameMode || !Character)
	{
		return FString();
	}

	const FVector& GoalLocation = GameMode->GetGoalLocation();
	const FString JumpKeys = FString::JoinBy(Character->GetJumpKeys(), TEXT(","), [](const FKey& Key) { return Key.ToString(); });

	return FString::Printf(TEXT("Round=%d Goal=(%d,%d) Distance=%d GoalRadius=%d Falling=%d JumpKeys=%s"),
		GameMode->GetRound(),
		FMath::RoundToInt32(GoalLocation.X),
		FMath::RoundToInt32(GoalLocation.Y),
		FMath::RoundToInt32(FVector::Dist2D(GoalLocation, Character->GetActorLocation())),
		FMath::RoundToInt32(ASampleGameMode::GoalRadius),
		Character->GetCharacterMovement()->IsFalling() ? 1 : 0,
		JumpKeys.IsEmpty() ? TEXT("none") : *JumpKeys);
}

void USampleAutoPlayAgent::TickRules(FAutoPlayInput& Input)
{
	const ASampleGameMode* GameMode = GetGameMode();
	const ASampleCharacter* Character = Cast<ASampleCharacter>(GetPlayerPawn());
	if (!GameMode || !Character)
	{
		return;
	}

	const FVector ToGoal = GameMode->GetGoalLocation() - Character->GetActorLocation();

	if (LastState != GameMode->GetState() || LastRound != GameMode->GetRound())
	{
		LastState = GameMode->GetState();
		LastRound = GameMode->GetRound();
		ClosestDistance = ToGoal.Size2D();
		LastProgressTime = GetWorld()->GetTimeSeconds();
		NumJumpPresses = 0;
		bHasJumped = false;
	}

	switch (GameMode->GetState())
	{
	case ESampleState::MoveToGoal:
		TickMoveToGoal(Input, ToGoal);
		break;

	case ESampleState::Wait:
		TickWait(Input, ToGoal);
		break;

	case ESampleState::Jump:
		TickJump(Input, *Character);
		break;

	case ESampleState::Clear:
		Finish(EAutoPlayResult::Clear);
		break;

	default:
		break;
	}
}

void USampleAutoPlayAgent::TickMoveToGoal(FAutoPlayInput& Input, const FVector& ToGoal)
{
	using namespace UE::AutoPlayBot::Private;

	LogDecision(TEXT("Move"), TEXT("OutsideGoal"));

	const double CurrentTime = GetWorld()->GetTimeSeconds();
	const float Distance = ToGoal.Size2D();
	if (Distance < ClosestDistance - MinProgressDistance)
	{
		ClosestDistance = Distance;
		LastProgressTime = CurrentTime;
	}
	else if (CurrentTime - LastProgressTime >= StuckTimeout)
	{
		Finish(EAutoPlayResult::Fail, TEXT("Stuck"));
		return;
	}

	Input.MoveToward(ToGoal, StopRadius);
}

void USampleAutoPlayAgent::TickWait(FAutoPlayInput& Input, const FVector& ToGoal)
{
	using namespace UE::AutoPlayBot::Private;

	if (ToGoal.Size2D() > StopRadius)
	{
		LogDecision(TEXT("Move"), TEXT("NearGoalEdge"));
		Input.MoveToward(ToGoal, StopRadius);
	}
	else
	{
		LogDecision(TEXT("Wait"), TEXT("InsideGoal"));
		Input.StopMovement();
	}
}

void USampleAutoPlayAgent::TickJump(FAutoPlayInput& Input, const ASampleCharacter& Character)
{
	using namespace UE::AutoPlayBot::Private;

	Input.StopMovement();

	// 跳んだ後は、着地して次の状態になるのを待つ。
	bHasJumped |= Character.GetCharacterMovement()->IsFalling();
	if (bHasJumped)
	{
		return;
	}

	if (NumJumpPresses == 0)
	{
		PressJump(Input, TEXT("GoalIsGreen"));
		return;
	}

	if (GetWorld()->GetTimeSeconds() - Input.GetLastPressTime() < JumpResponseTimeout)
	{
		return;
	}

	if (NumJumpPresses >= MaxJumpPresses)
	{
		Finish(EAutoPlayResult::Fail, TEXT("JumpIgnored"));
		return;
	}

	ReportProblem(TEXT("JumpIgnored"), FString::Printf(TEXT("Round=%d Key=%s"), LastRound, *Input.GetActionKey(JumpActionName).ToString()));
	PressJump(Input, TEXT("NoJumpAfter1s"));
}

void USampleAutoPlayAgent::PressJump(FAutoPlayInput& Input, const FString& Reason)
{
	LogDecision(TEXT("Press_Jump"), Reason);
	Input.PressAction(UE::AutoPlayBot::Private::JumpActionName);
	++NumJumpPresses;
}

ASampleGameMode* USampleAutoPlayAgent::GetGameMode() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetAuthGameMode<ASampleGameMode>() : nullptr;
}
