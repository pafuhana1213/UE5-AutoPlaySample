// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "SampleGameMode.generated.h"

class AStaticMeshActor;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UStaticMesh;

UENUM()
enum class ESampleState : uint8
{
	/** 円の外にいる。 */
	MoveToGoal,

	/** 円の中で、緑になるのを待っている。 */
	Wait,

	/** 円が緑になった。ジャンプして着地すると次へ進む。 */
	Jump,

	Clear,
};

/**
 * カプセルを円まで動かし、円が緑になったらジャンプするゲーム。3 回でクリア。
 * アセットを使わずに済むよう、床や円もここで作る。
 */
UCLASS()
class AUTOPLAYSAMPLE_API ASampleGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	static constexpr int32 NumRounds = 3;
	static constexpr float GoalRadius = 120.0f;

	ASampleGameMode();

	//~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	//~ End AActor Interface

	//~ Begin AGameModeBase Interface
	virtual void RestartPlayer(AController* NewPlayer) override;
	//~ End AGameModeBase Interface

	ESampleState GetState() const { return State; }
	int32 GetRound() const { return Round; }
	const FVector& GetGoalLocation() const { return GoalLocation; }

private:
	void SpawnStage();
	AStaticMeshActor* SpawnMeshActor(UStaticMesh* Mesh, const FVector& Location, const FVector& Scale);

	void SetState(ESampleState NewState);
	void AdvanceRound();

	void PlaceGoal();
	FVector FindRandomGoalLocation() const;

	UPROPERTY()
	TObjectPtr<UStaticMesh> FloorMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> GoalMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> GoalBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<AStaticMeshActor> GoalActor;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GoalMaterial;

	ESampleState State = ESampleState::MoveToGoal;
	int32 Round = 1;
	FVector GoalLocation = FVector::ZeroVector;

	/** 円の中にいる時間（秒）。 */
	float TimeInGoal = 0.0f;

	/** 円が緑になってからジャンプしたか。着地したら次へ進む。 */
	bool bHasJumped = false;

	bool bIsGoalRandom = false;
};
