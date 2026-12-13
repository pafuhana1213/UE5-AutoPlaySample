// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

/**
 * キーとスティックの入力を、FSlateApplication へ直接送るクラス。
 * 押したままのキーと倒したままの軸を覚えておき、ReleaseAll でまとめて元に戻せる。
 */
class SLATEAUTOPLAY_API FSlateInputSender
{
public:
	void KeyDown(const FKey& Key);
	void KeyUp(const FKey& Key);

	/** 軸の値を送る。実物のパッドと同じように、倒している間は毎フレーム送り、戻すときは 0 を送る。 */
	void SendAnalog(const FKey& Key, float Value);

	void ReleaseAll();

	bool IsKeyHeld(const FKey& Key) const { return HeldKeys.Contains(Key); }

private:
	TSet<FKey> HeldKeys;
	TSet<FKey> HeldAxes;
};
