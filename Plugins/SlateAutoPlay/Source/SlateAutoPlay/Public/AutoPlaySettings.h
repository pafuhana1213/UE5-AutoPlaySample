// Copyright (c) 2026 pafuhana1213. MIT License.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "InputCoreTypes.h"
#include "UObject/SoftObjectPtr.h"
#include "AutoPlaySettings.generated.h"

class UAutoPlayAgent;

/** 自動プレイの入力に使う機器。 */
UENUM()
enum class EAutoPlayInputDevice : uint8
{
	Gamepad,
	Keyboard,
};

/** 移動入力の「前」を、どの向きとして扱うか。 */
UENUM()
enum class EAutoPlayMoveSpace : uint8
{
	/** ワールドの X 軸。カメラの向きが固定のゲーム向け。 */
	World,

	/** コントローラーの Yaw。三人称テンプレートのような、視点の向きに進むゲーム向け。 */
	ControlYaw,
};

/** アクションの名前と、それを実行するキーの対応。 */
USTRUCT()
struct SLATEAUTOPLAY_API FAutoPlayAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Auto Play")
	FName Name;

	UPROPERTY(EditAnywhere, Category = "Auto Play")
	FKey GamepadKey;

	UPROPERTY(EditAnywhere, Category = "Auto Play")
	FKey KeyboardKey;
};

/** プロジェクト設定の「Auto Play」。 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "Auto Play"))
class SLATEAUTOPLAY_API UAutoPlaySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UAutoPlaySettings();

	/** ActionName に対応するキーを返す。登録されていなければ EKeys::Invalid。 */
	FKey FindActionKey(FName ActionName, EAutoPlayInputDevice InputDevice) const;

	/** ゲームの状態と規則を書いたクラス。規則方式と、手順の Expect で使う。 */
	UPROPERTY(Config, EditAnywhere, Category = "Auto Play")
	TSoftClassPtr<UAutoPlayAgent> AgentClass;

	UPROPERTY(Config, EditAnywhere, Category = "Auto Play")
	EAutoPlayMoveSpace MoveSpace = EAutoPlayMoveSpace::ControlYaw;

	/** 手順の Press や、規則の PressAction で使う名前の一覧。 */
	UPROPERTY(Config, EditAnywhere, Category = "Auto Play")
	TArray<FAutoPlayAction> Actions;
};
