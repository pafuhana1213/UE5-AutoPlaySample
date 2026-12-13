// Copyright (c) 2026 pafuhana1213. MIT License.

#include "AutoPlaySettings.h"

UAutoPlaySettings::UAutoPlaySettings()
{
	FAutoPlayAction& JumpAction = Actions.AddDefaulted_GetRef();
	JumpAction.Name = TEXT("Jump");
	JumpAction.GamepadKey = EKeys::Gamepad_FaceButton_Bottom;
	JumpAction.KeyboardKey = EKeys::SpaceBar;
}

FKey UAutoPlaySettings::FindActionKey(FName ActionName, EAutoPlayInputDevice InputDevice) const
{
	for (const FAutoPlayAction& Action : Actions)
	{
		if (Action.Name == ActionName)
		{
			return InputDevice == EAutoPlayInputDevice::Gamepad ? Action.GamepadKey : Action.KeyboardKey;
		}
	}

	return EKeys::Invalid;
}
