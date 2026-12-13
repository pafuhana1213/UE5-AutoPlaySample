// Copyright (c) 2026 pafuhana1213. MIT License.

#include "SampleHUD.h"

#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "SampleGameMode.h"

namespace UE::AutoPlaySample::Private
{
	static const TCHAR* GetStateMessage(ESampleState State)
	{
		switch (State)
		{
		case ESampleState::MoveToGoal:
			return TEXT("Move to the circle");
		case ESampleState::Wait:
			return TEXT("Wait...");
		case ESampleState::Jump:
			return TEXT("JUMP!");
		case ESampleState::Clear:
			return TEXT("CLEAR!");
		default:
			return TEXT("");
		}
	}
}

void ASampleHUD::DrawHUD()
{
	Super::DrawHUD();

	const ASampleGameMode* GameMode = GetWorld()->GetAuthGameMode<ASampleGameMode>();
	if (!GameMode)
	{
		return;
	}

	constexpr float Margin = 32.0f;
	const FString RoundText = FString::Printf(TEXT("%d / %d"), GameMode->GetRound(), ASampleGameMode::NumRounds);
	DrawText(RoundText, FLinearColor::White, Margin, Margin, nullptr, 2.0f);
	DrawText(UE::AutoPlaySample::Private::GetStateMessage(GameMode->GetState()), FLinearColor::White, Margin, 90.0f, nullptr, 2.0f);

#if !UE_BUILD_SHIPPING
	// キーの割り当ては Config/DefaultInput.ini の DebugExecBindings にある。
	DrawText(TEXT("[1] Auto Play (Rules)   [2] Auto Play (Steps)   [R] Restart"), FLinearColor::White, Margin, Canvas->ClipY - 56.0f, nullptr, 1.5f);
#endif
}
