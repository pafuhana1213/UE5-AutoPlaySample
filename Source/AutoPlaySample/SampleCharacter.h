// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "SampleCharacter.generated.h"

class UCameraComponent;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInputMappingContext;
class UMaterialInterface;
class UStaticMesh;
struct FInputActionValue;

/** 移動とジャンプができるプレイヤー。入力は Enhanced Input で受け取る。 */
UCLASS()
class AUTOPLAYSAMPLE_API ASampleCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ASampleCharacter();

	//~ Begin AActor Interface
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	//~ End AActor Interface

	//~ Begin APawn Interface
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	//~ End APawn Interface

	/** 今ジャンプに割り当てられているキー。 */
	TArray<FKey> GetJumpKeys() const;

private:
	void AddBodyPart(FName PartName, UStaticMesh* PartMesh, const FVector& Scale, float Height);

	void Move(const FInputActionValue& Value);

	/** キーの割り当てを作り直す。Sample.BreakJumpInput が 1 なら、ジャンプだけ割り当てない。 */
	void RebuildInputMapping();

	UEnhancedInputLocalPlayerSubsystem* GetInputSubsystem() const;

	UPROPERTY(VisibleAnywhere, Category = "Sample")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BodyBaseMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> InputMapping;

	bool bIsJumpInputBroken = false;
};
