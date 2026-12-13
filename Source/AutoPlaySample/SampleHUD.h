// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "SampleHUD.generated.h"

/** 今の状態と、自動プレイの始め方を画面に出す。 */
UCLASS()
class AUTOPLAYSAMPLE_API ASampleHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void DrawHUD() override;
};
