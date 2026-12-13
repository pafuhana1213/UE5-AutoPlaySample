// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "AutoPlaySettings.h"
#include "InputCoreTypes.h"
#include "SlateInputSender.h"
#include "UObject/WeakObjectPtrTemplates.h"

class APlayerController;

/**
 * 「目標へ移動する」「ジャンプを押す」といった操作を、パッドかキーボードの入力に変えて送るクラス。
 * 使う側は、どちらの機器で動かしているかを気にしなくてよい。
 */
class SLATEAUTOPLAY_API FAutoPlayInput
{
public:
	void SetInputDevice(EAutoPlayInputDevice InInputDevice) { InputDevice = InInputDevice; }
	void SetPlayerController(APlayerController* InPlayerController) { PlayerController = InPlayerController; }

	/** 短く押したキーを、時間が来たら離す。毎フレーム呼ぶ。 */
	void Tick(double InCurrentTime);

	/**
	 * 目標へ向かって移動入力を送る。着くまで毎フレーム呼ぶ。
	 *
	 * @param ToTarget          現在地から目標までのベクトル（ワールド座標）。高さは見ない。
	 * @param AcceptanceRadius  この距離まで近づいたら入力を止める。
	 */
	void MoveToward(const FVector& ToTarget, float AcceptanceRadius);

	void StopMovement();

	/** プロジェクト設定の Actions にある名前で、キーを短く押す。 */
	void PressAction(FName ActionName);

	/** キーを短く押す。 */
	void PressKey(const FKey& Key);

	void ReleaseAll();

	FKey GetActionKey(FName ActionName) const;

	bool IsKeyHeld(const FKey& Key) const { return InputSender.IsKeyHeld(Key); }

	/** 最後に PressKey か PressAction を呼んだ時刻。 */
	double GetLastPressTime() const { return LastPressTime; }

private:
	void MoveWithKeys(const FVector2D& ToTarget, float AcceptanceRadius);
	void UpdateDirectionKeys(float Distance, float AcceptanceRadius, const FKey& PositiveKey, const FKey& NegativeKey);

	void SetKeyHeld(const FKey& Key, bool bHeld);
	void SetStick(const FVector2D& Stick);
	void LogStickIfChanged(const FVector2D& Stick);

	FSlateInputSender InputSender;
	TWeakObjectPtr<APlayerController> PlayerController;
	EAutoPlayInputDevice InputDevice = EAutoPlayInputDevice::Gamepad;

	/** 短く押している途中のキー。押していなければ Invalid。 */
	FKey PressedKey;

	double CurrentTime = 0.0;
	double LastPressTime = 0.0;
	FVector2D LastLoggedStick = FVector2D::ZeroVector;
};
