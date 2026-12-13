// Copyright (c) 2026 pafuhana1213. MIT License.

#include "AutoPlayInput.h"

#include "AutoPlayLog.h"
#include "GameFramework/PlayerController.h"
#include "Math/RotationMatrix.h"

namespace UE::SlateAutoPlay::Private
{
	/** 短く押すときに、キーを押しておく時間（秒）。 */
	static constexpr double KeyPressDuration = 0.1;

	/** スティックの向きがこの角度より大きく変わったら、ログに残す。 */
	static constexpr float StickLogAngleDegrees = 15.0f;

	// 押し始める距離と離す距離を分けて、キーの連打を防ぐ。
	// 前後と左右がどちらも半径の 0.6 倍以内なら必ず円の中にいるので、円の手前で止まることはない。
	static constexpr float KeyDownDistanceRatio = 0.6f;
	static constexpr float KeyUpDistanceRatio = 0.3f;
}

void FAutoPlayInput::Tick(double InCurrentTime)
{
	CurrentTime = InCurrentTime;

	if (PressedKey.IsValid() && CurrentTime - LastPressTime >= UE::SlateAutoPlay::Private::KeyPressDuration)
	{
		SetKeyHeld(PressedKey, false);
		PressedKey = EKeys::Invalid;
	}
}

void FAutoPlayInput::MoveToward(const FVector& ToTarget, float AcceptanceRadius)
{
	if (ToTarget.Size2D() <= AcceptanceRadius)
	{
		StopMovement();
		return;
	}

	FVector ForwardDirection = FVector::ForwardVector;
	FVector RightDirection = FVector::RightVector;
	if (PlayerController.IsValid() && GetDefault<UAutoPlaySettings>()->MoveSpace == EAutoPlayMoveSpace::ControlYaw)
	{
		const FRotator YawRotation(0.0, PlayerController->GetControlRotation().Yaw, 0.0);
		ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);
		RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);
	}

	// スティックに合わせて、X を右、Y を前にそろえる。
	const FVector2D StickSpaceToTarget(FVector::DotProduct(ToTarget, RightDirection), FVector::DotProduct(ToTarget, ForwardDirection));
	if (InputDevice == EAutoPlayInputDevice::Gamepad)
	{
		SetStick(StickSpaceToTarget.GetSafeNormal());
	}
	else
	{
		MoveWithKeys(StickSpaceToTarget, AcceptanceRadius);
	}
}

void FAutoPlayInput::StopMovement()
{
	if (InputDevice == EAutoPlayInputDevice::Gamepad)
	{
		SetStick(FVector2D::ZeroVector);
	}
	else
	{
		SetKeyHeld(EKeys::W, false);
		SetKeyHeld(EKeys::A, false);
		SetKeyHeld(EKeys::S, false);
		SetKeyHeld(EKeys::D, false);
	}
}

void FAutoPlayInput::PressAction(FName ActionName)
{
	const FKey ActionKey = GetActionKey(ActionName);
	if (!ActionKey.IsValid())
	{
		UE_LOG(LogAutoPlay, Error, TEXT("[AutoPlay] Error=UnknownAction Value=%s"), *ActionName.ToString());
		return;
	}

	PressKey(ActionKey);
}

void FAutoPlayInput::PressKey(const FKey& Key)
{
	// 覚えておけるのは 1 つなので、前に押したキーが残っていれば先に離す。
	if (PressedKey.IsValid() && PressedKey != Key)
	{
		SetKeyHeld(PressedKey, false);
	}

	SetKeyHeld(Key, true);
	PressedKey = Key;
	LastPressTime = CurrentTime;
}

void FAutoPlayInput::ReleaseAll()
{
	LogStickIfChanged(FVector2D::ZeroVector);
	InputSender.ReleaseAll();
	PressedKey = EKeys::Invalid;
}

FKey FAutoPlayInput::GetActionKey(FName ActionName) const
{
	return GetDefault<UAutoPlaySettings>()->FindActionKey(ActionName, InputDevice);
}

void FAutoPlayInput::MoveWithKeys(const FVector2D& ToTarget, float AcceptanceRadius)
{
	UpdateDirectionKeys(ToTarget.Y, AcceptanceRadius, EKeys::W, EKeys::S);
	UpdateDirectionKeys(ToTarget.X, AcceptanceRadius, EKeys::D, EKeys::A);
}

void FAutoPlayInput::UpdateDirectionKeys(float Distance, float AcceptanceRadius, const FKey& PositiveKey, const FKey& NegativeKey)
{
	const float KeyDownDistance = AcceptanceRadius * UE::SlateAutoPlay::Private::KeyDownDistanceRatio;
	const float KeyUpDistance = AcceptanceRadius * UE::SlateAutoPlay::Private::KeyUpDistanceRatio;

	SetKeyHeld(PositiveKey, Distance > (IsKeyHeld(PositiveKey) ? KeyUpDistance : KeyDownDistance));
	SetKeyHeld(NegativeKey, -Distance > (IsKeyHeld(NegativeKey) ? KeyUpDistance : KeyDownDistance));
}

void FAutoPlayInput::SetKeyHeld(const FKey& Key, bool bHeld)
{
	if (IsKeyHeld(Key) == bHeld)
	{
		return;
	}

	if (bHeld)
	{
		InputSender.KeyDown(Key);
	}
	else
	{
		InputSender.KeyUp(Key);
	}

	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Input Key=%s Event=%s"), *Key.ToString(), bHeld ? TEXT("Down") : TEXT("Up"));
}

void FAutoPlayInput::SetStick(const FVector2D& Stick)
{
	InputSender.SendAnalog(EKeys::Gamepad_LeftX, Stick.X);
	InputSender.SendAnalog(EKeys::Gamepad_LeftY, Stick.Y);
	LogStickIfChanged(Stick);
}

void FAutoPlayInput::LogStickIfChanged(const FVector2D& Stick)
{
	// スティックは毎フレーム送るので、倒し始め、離したとき、向きが大きく変わったときだけ残す。
	const bool bIsTilted = !Stick.IsNearlyZero();
	const bool bWasTilted = !LastLoggedStick.IsNearlyZero();
	const float MinDot = FMath::Cos(FMath::DegreesToRadians(UE::SlateAutoPlay::Private::StickLogAngleDegrees));
	const bool bDirectionChanged = bIsTilted && FVector2D::DotProduct(Stick, LastLoggedStick) <= MinDot;
	if (bIsTilted == bWasTilted && !bDirectionChanged)
	{
		return;
	}

	LastLoggedStick = Stick;
	UE_LOG(LogAutoPlay, Display, TEXT("[AutoPlay] Input Stick=(%.2f,%.2f)"), Stick.X, Stick.Y);
}
