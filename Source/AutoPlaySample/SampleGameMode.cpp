// Copyright (c) 2026 pafuhana1213. MIT License.

#include "SampleGameMode.h"

#include "Components/LightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/SkyLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "SampleCharacter.h"
#include "SampleHUD.h"
#include "UObject/ConstructorHelpers.h"

DEFINE_LOG_CATEGORY_STATIC(LogSample, Log, All);

namespace UE::AutoPlaySample::Private
{
	static TAutoConsoleVariable<bool> CVarRandomGoal(
		TEXT("Sample.RandomGoal"),
		false,
		TEXT("Places the goal circle at a random location."));

	static const FVector PlayerStartLocation(-700.0, -400.0, 100.0);

	/** 円が緑になるまでの時間（秒）。 */
	static constexpr float WaitDuration = 1.0f;

	static FLinearColor GetGoalColor(ESampleState State)
	{
		switch (State)
		{
		case ESampleState::MoveToGoal:
			return FLinearColor::Blue;
		case ESampleState::Wait:
			return FLinearColor::Yellow;
		default:
			return FLinearColor::Green;
		}
	}
}

ASampleGameMode::ASampleGameMode()
{
	PrimaryActorTick.bCanEverTick = true;

	DefaultPawnClass = ASampleCharacter::StaticClass();
	HUDClass = ASampleHUD::StaticClass();

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CubeMeshFinder(TEXT("/Engine/BasicShapes/Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	FloorMesh = CubeMeshFinder.Object;
	GoalMesh = CylinderMeshFinder.Object;
	GoalBaseMaterial = MaterialFinder.Object;
}

void ASampleGameMode::BeginPlay()
{
	SpawnStage();
	PlaceGoal();
	SetState(ESampleState::MoveToGoal);

	Super::BeginPlay();
}

void ASampleGameMode::RestartPlayer(AController* NewPlayer)
{
	// マップの PlayerStart は使わず、床の上の決まった場所に出す。
	RestartPlayerAtTransform(NewPlayer, FTransform(UE::AutoPlaySample::Private::PlayerStartLocation));
}

void ASampleGameMode::SpawnStage()
{
	UWorld* World = GetWorld();

	SpawnMeshActor(FloorMesh, FVector(0.0, 0.0, -50.0), FVector(20.0, 12.0, 1.0));

	// エンジン標準の円柱は、半径が 50 cm。
	const double GoalScale = GoalRadius / 50.0;
	GoalActor = SpawnMeshActor(GoalMesh, FVector::ZeroVector, FVector(GoalScale, GoalScale, 0.04));
	GoalActor->SetActorEnableCollision(false);
	GoalMaterial = UMaterialInstanceDynamic::Create(GoalBaseMaterial, this);
	GoalActor->GetStaticMeshComponent()->SetMaterial(0, GoalMaterial);

	ADirectionalLight* DirectionalLight = World->SpawnActor<ADirectionalLight>();
	DirectionalLight->SetMobility(EComponentMobility::Movable);
	DirectionalLight->SetActorRotation(FRotator(-60.0, -35.0, 0.0));
	DirectionalLight->GetLightComponent()->SetIntensity(3.0f);

	World->SpawnActor<ASkyLight>();
}

AStaticMeshActor* ASampleGameMode::SpawnMeshActor(UStaticMesh* Mesh, const FVector& Location, const FVector& Scale)
{
	AStaticMeshActor* MeshActor = GetWorld()->SpawnActor<AStaticMeshActor>(Location, FRotator::ZeroRotator);
	MeshActor->SetMobility(EComponentMobility::Movable);
	MeshActor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
	MeshActor->SetActorScale3D(Scale);
	return MeshActor;
}

void ASampleGameMode::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (State == ESampleState::MoveToGoal && bIsGoalRandom != UE::AutoPlaySample::Private::CVarRandomGoal.GetValueOnGameThread())
	{
		PlaceGoal();
	}

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const ASampleCharacter* Character = PlayerController ? PlayerController->GetPawn<ASampleCharacter>() : nullptr;
	if (!Character)
	{
		return;
	}

	const bool bIsInGoal = FVector::Dist2D(Character->GetActorLocation(), GoalLocation) <= GoalRadius;
	const bool bIsFalling = Character->GetCharacterMovement()->IsFalling();

	switch (State)
	{
	case ESampleState::MoveToGoal:
		if (bIsInGoal && !bIsFalling)
		{
			SetState(ESampleState::Wait);
		}
		break;

	case ESampleState::Wait:
		TimeInGoal += DeltaSeconds;
		if (!bIsInGoal || bIsFalling)
		{
			SetState(ESampleState::MoveToGoal);
		}
		else if (TimeInGoal >= UE::AutoPlaySample::Private::WaitDuration)
		{
			SetState(ESampleState::Jump);
		}
		break;

	case ESampleState::Jump:
		if (bHasJumped)
		{
			if (!bIsFalling)
			{
				AdvanceRound();
			}
		}
		else if (!bIsInGoal)
		{
			SetState(ESampleState::MoveToGoal);
		}
		else if (bIsFalling)
		{
			bHasJumped = true;
		}
		break;

	default:
		break;
	}
}

void ASampleGameMode::SetState(ESampleState NewState)
{
	State = NewState;
	TimeInGoal = 0.0f;
	bHasJumped = false;

	GoalMaterial->SetVectorParameterValue(TEXT("Color"), UE::AutoPlaySample::Private::GetGoalColor(State));
	UE_LOG(LogSample, Display, TEXT("[Sample] State=%s Round=%d"), *StaticEnum<ESampleState>()->GetNameStringByValue(static_cast<int64>(State)), Round);
}

void ASampleGameMode::AdvanceRound()
{
	if (Round >= NumRounds)
	{
		SetState(ESampleState::Clear);
		return;
	}

	++Round;
	PlaceGoal();
	SetState(ESampleState::MoveToGoal);
}

void ASampleGameMode::PlaceGoal()
{
	// Content/Scenarios/ClearGame.txt の MoveTo と同じ座標。変えるときは、両方を直すこと。
	static const FVector FixedGoalLocations[NumRounds] =
	{
		FVector(-300.0, -200.0, 3.0),
		FVector(300.0, -200.0, 3.0),
		FVector(300.0, 300.0, 3.0),
	};

	bIsGoalRandom = UE::AutoPlaySample::Private::CVarRandomGoal.GetValueOnGameThread();
	GoalLocation = bIsGoalRandom ? FindRandomGoalLocation() : FixedGoalLocations[Round - 1];
	GoalActor->SetActorLocation(GoalLocation);
}

FVector ASampleGameMode::FindRandomGoalLocation() const
{
	constexpr int32 MaxAttempts = 100;
	constexpr double MinDistance = 400.0;

	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* PlayerPawn = PlayerController ? PlayerController->GetPawn() : nullptr;
	const FVector PlayerLocation = PlayerPawn ? PlayerPawn->GetActorLocation() : UE::AutoPlaySample::Private::PlayerStartLocation;

	for (int32 Attempt = 0; Attempt < MaxAttempts; ++Attempt)
	{
		// 今の円とプレイヤーの、どちらからも離れた場所を選ぶ。
		const FVector Candidate(FMath::FRandRange(-800.0, 800.0), FMath::FRandRange(-400.0, 400.0), 3.0);
		if (FVector::Dist2D(Candidate, GoalLocation) >= MinDistance && FVector::Dist2D(Candidate, PlayerLocation) >= MinDistance)
		{
			return Candidate;
		}
	}

	return GoalLocation;
}
