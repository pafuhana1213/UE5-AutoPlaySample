// Copyright (c) 2026 pafuhana1213. MIT License.

#include "SlateInputSender.h"

#include "Framework/Application/SlateApplication.h"
#include "Input/Events.h"

namespace UE::SlateAutoPlay::Private
{
	static FKeyEvent MakeKeyEvent(const FKey& Key)
	{
		const uint32* KeyCode = nullptr;
		const uint32* CharacterCode = nullptr;
		FInputKeyManager::Get().GetCodesFromKey(Key, KeyCode, CharacterCode);

		return FKeyEvent(
			Key,
			FModifierKeysState(),
			/*InUserIndex=*/ 0,
			/*bInIsRepeat=*/ false,
			CharacterCode ? *CharacterCode : 0,
			KeyCode ? *KeyCode : 0);
	}
}

void FSlateInputSender::KeyDown(const FKey& Key)
{
	if (!FSlateApplication::IsInitialized() || HeldKeys.Contains(Key))
	{
		return;
	}

	HeldKeys.Add(Key);
	FSlateApplication::Get().ProcessKeyDownEvent(UE::SlateAutoPlay::Private::MakeKeyEvent(Key));
}

void FSlateInputSender::KeyUp(const FKey& Key)
{
	if (!FSlateApplication::IsInitialized() || !HeldKeys.Contains(Key))
	{
		return;
	}

	HeldKeys.Remove(Key);
	FSlateApplication::Get().ProcessKeyUpEvent(UE::SlateAutoPlay::Private::MakeKeyEvent(Key));
}

void FSlateInputSender::SendAnalog(const FKey& Key, float Value)
{
	if (!FSlateApplication::IsInitialized())
	{
		return;
	}

	if (FMath::IsNearlyZero(Value))
	{
		HeldAxes.Remove(Key);
	}
	else
	{
		HeldAxes.Add(Key);
	}

	const FAnalogInputEvent AnalogEvent(
		Key,
		FModifierKeysState(),
		/*InUserIndex=*/ 0,
		/*bInIsRepeat=*/ false,
		/*InCharacterCode=*/ 0,
		/*InKeyCode=*/ 0,
		Value);
	FSlateApplication::Get().ProcessAnalogInputEvent(AnalogEvent);
}

void FSlateInputSender::ReleaseAll()
{
	// KeyUp と SendAnalog が元の TSet を書き換えるので、コピーに対して回す。
	const TArray<FKey> KeysToRelease = HeldKeys.Array();
	for (const FKey& Key : KeysToRelease)
	{
		KeyUp(Key);
	}

	const TArray<FKey> AxesToRelease = HeldAxes.Array();
	for (const FKey& AxisKey : AxesToRelease)
	{
		SendAnalog(AxisKey, 0.0f);
	}
}
