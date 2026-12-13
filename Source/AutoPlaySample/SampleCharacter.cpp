// Copyright (c) 2026 pafuhana1213. MIT License.

#include "SampleCharacter.h"

#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/StaticMesh.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "HAL/IConsoleManager.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace UE::AutoPlaySample::Private
{
	static TAutoConsoleVariable<bool> CVarBreakJumpInput(
		TEXT("Sample.BreakJumpInput"),
		false,
		TEXT("Removes the key mappings for jump. The jump function itself keeps working."));
}

ASampleCharacter::ASampleCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	bUseControllerRotationYaw = false;

	GetCharacterMovement()->JumpZVelocity = 600.0f;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderMeshFinder(TEXT("/Engine/BasicShapes/Cylinder"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereMeshFinder(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Engine/BasicShapes/BasicShapeMaterial"));
	BodyBaseMaterial = MaterialFinder.Object;

	// 円柱と球を重ねて、カプセルの形にする。
	AddBodyPart(TEXT("Body"), CylinderMeshFinder.Object, FVector(0.7, 0.7, 1.1), 0.0f);
	AddBodyPart(TEXT("Head"), SphereMeshFinder.Object, FVector(0.7), 55.0f);
	AddBodyPart(TEXT("Feet"), SphereMeshFinder.Object, FVector(0.7), -55.0f);

	// 床全体とジャンプが見えるように、プレイヤーには付いていかない固定のカメラにする。
	const FRotator CameraRotation(-40.0, 0.0, 0.0);
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);
	Camera->SetUsingAbsoluteLocation(true);
	Camera->SetUsingAbsoluteRotation(true);
	Camera->SetRelativeLocationAndRotation(CameraRotation.Vector() * -2000.0, CameraRotation);
}

void ASampleCharacter::AddBodyPart(FName PartName, UStaticMesh* PartMesh, const FVector& Scale, float Height)
{
	UStaticMeshComponent* BodyPart = CreateDefaultSubobject<UStaticMeshComponent>(PartName);
	BodyPart->SetupAttachment(RootComponent);
	BodyPart->SetStaticMesh(PartMesh);
	BodyPart->SetRelativeLocation(FVector(0.0, 0.0, Height));
	BodyPart->SetRelativeScale3D(Scale);
	BodyPart->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ASampleCharacter::BeginPlay()
{
	Super::BeginPlay();

	UMaterialInstanceDynamic* BodyMaterial = UMaterialInstanceDynamic::Create(BodyBaseMaterial, this);
	BodyMaterial->SetVectorParameterValue(TEXT("Color"), FLinearColor(1.0f, 0.3f, 0.02f));

	TInlineComponentArray<UStaticMeshComponent*> BodyParts(this);
	for (UStaticMeshComponent* BodyPart : BodyParts)
	{
		BodyPart->SetMaterial(0, BodyMaterial);
	}
}

void ASampleCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bIsJumpInputBroken != UE::AutoPlaySample::Private::CVarBreakJumpInput.GetValueOnGameThread())
	{
		RebuildInputMapping();
	}
}

void ASampleCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	// アセットを使わないサンプルにするため、InputAction もコードで作る。
	MoveAction = NewObject<UInputAction>(this);
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	JumpAction = NewObject<UInputAction>(this);
	JumpAction->ValueType = EInputActionValueType::Boolean;

	UEnhancedInputComponent* EnhancedInputComponent = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ASampleCharacter::Move);
	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
	EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

	RebuildInputMapping();
}

void ASampleCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D MoveInput = Value.Get<FVector2D>();
	AddMovementInput(FVector::ForwardVector, MoveInput.Y);
	AddMovementInput(FVector::RightVector, MoveInput.X);
}

void ASampleCharacter::RebuildInputMapping()
{
	UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem();
	if (!InputSubsystem)
	{
		return;
	}

	if (InputMapping)
	{
		InputSubsystem->RemoveMappingContext(InputMapping);
	}
	InputMapping = NewObject<UInputMappingContext>(this);

	// デッドゾーンが無いと、触っていないスティックのわずかな傾きで流れ続ける。
	FEnhancedActionKeyMapping& StickMapping = InputMapping->MapKey(MoveAction, EKeys::Gamepad_Left2D);
	StickMapping.Modifiers.Add(NewObject<UInputModifierDeadZone>(InputMapping));

	// キーの値は X に入るので、前後の W と S は Y に入れ替える。
	FEnhancedActionKeyMapping& ForwardMapping = InputMapping->MapKey(MoveAction, EKeys::W);
	ForwardMapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputMapping));

	FEnhancedActionKeyMapping& BackwardMapping = InputMapping->MapKey(MoveAction, EKeys::S);
	BackwardMapping.Modifiers.Add(NewObject<UInputModifierSwizzleAxis>(InputMapping));
	BackwardMapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));

	InputMapping->MapKey(MoveAction, EKeys::D);

	FEnhancedActionKeyMapping& LeftMapping = InputMapping->MapKey(MoveAction, EKeys::A);
	LeftMapping.Modifiers.Add(NewObject<UInputModifierNegate>(InputMapping));

	bIsJumpInputBroken = UE::AutoPlaySample::Private::CVarBreakJumpInput.GetValueOnGameThread();
	if (!bIsJumpInputBroken)
	{
		InputMapping->MapKey(JumpAction, EKeys::SpaceBar);
		InputMapping->MapKey(JumpAction, EKeys::Gamepad_FaceButton_Bottom);
	}

	InputSubsystem->AddMappingContext(InputMapping, 0);
}

TArray<FKey> ASampleCharacter::GetJumpKeys() const
{
	const UEnhancedInputLocalPlayerSubsystem* InputSubsystem = GetInputSubsystem();
	return InputSubsystem && JumpAction ? InputSubsystem->QueryKeysMappedToAction(JumpAction) : TArray<FKey>();
}

UEnhancedInputLocalPlayerSubsystem* ASampleCharacter::GetInputSubsystem() const
{
	const APlayerController* PlayerController = GetController<APlayerController>();
	const ULocalPlayer* LocalPlayer = PlayerController ? PlayerController->GetLocalPlayer() : nullptr;
	return ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
}
