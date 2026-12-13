# UE5 Auto Play Sample

UE5 のゲームを、エディタ（PIE）でもパッケージでも、同じ仕組みで自動プレイさせるサンプルです。
パッドとキーボードの入力を Slate へ直接送るので、ゲーム側の入力処理（Enhanced Input など）を人の操作と同じように通ります。

*A small UE5 sample that plays a game automatically, in PIE and in packaged builds, by sending input directly to Slate.*

- 対応: Unreal Engine 5.8 / Windows
- アセットなし。C++ とエンジン標準の図形だけで動きます

解説：https://pafuhana1213.hatenablog.com/entry/2026/12/14/000722

## ゲーム

カプセルを円まで動かし、1 秒待って、円が緑になったらジャンプします。3 回でクリアです。

| 操作 | パッド | キーボード |
|---|---|---|
| 移動 | 左スティック | WASD |
| ジャンプ | A | スペース |

## 自動プレイの 2 つの方式

| | 手順方式（Steps） | 規則方式（Rules） |
|---|---|---|
| 書くもの | テキストの手順 | 状態ごとの規則（C++） |
| 場所 | `Content/Scenarios/ClearGame.txt` | `Source/AutoPlayBot/SampleAutoPlayAgent.cpp` |
| 向いていること | 決まった操作が仕様どおりに動くかの確認 | 状況が変わるゲームを通しで遊ぶこと |

## 動かし方

### エディタ

1. `AutoPlaySample.uproject` を開く（C++ のビルドが必要です）
2. 再生して、キーを押す

| キー | 動き |
|---|---|
| 1 | 規則方式で自動プレイする（パッドの入力） |
| 2 | 手順方式で自動プレイする（キーボードの入力） |
| R | 最初からやり直す |

キーを押しても動かないときは、一度ゲーム画面をクリックしてください。キーの割り当ては `Config/DefaultInput.ini` の `DebugExecBindings` にあります。

引数を変えて動かすときは、再生中に、出力ログの下にある入力欄かコンソールへコマンドを入れます。

```
AutoPlay.Start Mode=Rules Input=Keyboard
AutoPlay.Start Mode=Steps Scenario=ClearGame Input=Gamepad
```

| 引数 | 値 | 既定 |
|---|---|---|
| `Mode` | `Rules` / `Steps` | `Rules` |
| `Scenario` | `Content/Scenarios` にあるファイル名（拡張子なし） | なし（Steps では必須） |
| `Input` | `Gamepad` / `Keyboard` | `Gamepad` |
| `TimeoutSec` | 全体の制限時間（秒、実時間） | `60` |
| `Quit` | `1` で、終わったらゲームを閉じる | `0` |

途中で止めるときは `AutoPlay.Stop` です。

### パッケージ

```powershell
.\Scripts\package.ps1
.\Scripts\run_package.ps1 -Mode Rules -InputDevice Gamepad
.\Scripts\run_package.ps1 -Mode Steps -InputDevice Keyboard
```

`run_package.ps1` は、ログの `Result=` の行を読んで、クリアなら終了コード 0、失敗なら 1 を返します。ゲームの exe の終了コードは、失敗しても 0 です（UE 5.8 では、通常の終了で終了コードを渡しても反映されません）。ログは `Saved/AutoPlay` に残ります。自動プレイの行だけを抜き出した `.autoplay.txt` も作るので、失敗したときはまずこれを読みます。

## 違いを試す

コンソール変数を入れてから、自動プレイを始めます。パッケージでは、スクリプトに引数を付けます。

| コンソール変数 | スクリプトの引数 | 起きること |
|---|---|---|
| `Sample.RandomGoal 1` | `-RandomGoal` | 円の場所がランダムになる。規則方式はクリアし、手順方式は失敗する |
| `Sample.BreakJumpInput 1` | `-BreakJumpInput` | ジャンプのキー割り当てだけが外れる。どちらの方式も失敗として見つける |

`Sample.BreakJumpInput` では、ジャンプの関数は正しいままです。関数を直接呼ぶテストでは見つからない種類の不具合です。

## ログで原因を追う

自動プレイは、判断・行動・結果・状況を 1 行ずつログに出します。失敗したときに、人でも生成 AI でも、ログだけで原因を追えるようにするためです。

| 行 | 内容 |
|---|---|
| `Decide Action= Reason=` | 何をなぜ選んだか（規則方式） |
| `Step Line= Command=` | 手順の何行目を実行しているか（手順方式） |
| `Input Key= Event=` / `Input Stick=` | 送った入力 |
| `State=` | ゲームの状態が変わった |
| `Situation Cause= State= Pos= Speed= Focus= …` | その瞬間の状況。開始、状態の変化、1 秒おき、問題を見つけたとき、失敗したときに出る |
| `Problem Type=` / `Result=` | 見つけた問題と、最後の結果 |

`-BreakJumpInput` を付けて動かすと、`Situation` の行に `JumpKeys=none` と出ます。ジャンプのキーが 1 つも割り当てられていない、と分かります。

自分のゲームでは、`UAutoPlayAgent::DescribeSituation` に「失敗の原因になりそうな値」を書いてください。`Situation` の行の後ろに付きます。

## 自分のプロジェクトで使う

汎用の部分は `Plugins/SlateAutoPlay` にまとまっています。C++ をビルドできるプロジェクトが必要です。

1. `Plugins/SlateAutoPlay` を、自分のプロジェクトの `Plugins` へコピーする
2. `.uproject` の `Plugins` に足す

```json
{
  "Name": "SlateAutoPlay",
  "Enabled": true,
  "TargetConfigurationDenyList": [ "Shipping" ]
}
```

3. `Content/Scenarios/<名前>.txt` に手順を書き、`AutoPlay.Start Mode=Steps Scenario=<名前>` で始める

```
MoveTo 400 300
Wait 1
Press Jump
```

| 命令 | 内容 |
|---|---|
| `MoveTo X Y` | 座標（cm）へ移動する。5 秒で着かなければ失敗（手順の秒数は、どれもゲーム内の時間） |
| `Wait 秒` | 待つ |
| `Press 名前` | ボタンを短く押す。設定の名前か、`Gamepad_FaceButton_Right` のようなキー名 |
| `Expect 状態名 秒` | その秒数以内に、ゲームがその状態になるか確かめる |

パッケージでも使うときは、`DefaultGame.ini` に手順のフォルダーを足します。

```ini
[/Script/UnrealEd.ProjectPackagingSettings]
+DirectoriesToAlwaysStageAsNonUFS=(Path="Scenarios")
```

### 状態の確認と規則方式

`Expect` と規則方式には、ゲームの状態を教えるクラスが要ります。`UAutoPlayAgent` を継承したクラスを 1 つ作り、`DefaultGame.ini` で指定します。

```ini
[/Script/SlateAutoPlay.AutoPlaySettings]
AgentClass=/Script/MyAutoPlay.MyAutoPlayAgent
```

継承したクラスは、Shipping から外した専用モジュールに置いてください。ゲーム本体のモジュールから参照すると、Shipping のビルドが通らなくなります。`Source/AutoPlayBot` が見本です。

### 設定

プロジェクト設定の Auto Play で変えられます。

| 設定 | 内容 |
|---|---|
| `AgentClass` | ゲームの状態と規則を書いたクラス |
| `MoveSpace` | 移動の基準。`ControlYaw` は視点の向き（三人称テンプレートなど）、`World` は世界の向き |
| `Actions` | `Press` で使う名前と、パッド・キーボードのキーの対応 |

## できないこと

- マウスと UI の操作、右スティック、複数のプレイヤーには対応していません
- 移動に使うのは、左スティックと WASD だけです。矢印キーなど、ほかのキーには変えられません
- `MoveTo` は目標へまっすぐ進みます。障害物は避けません
- 実物のパッドをつないでいると、その入力も同時に届きます。デッドゾーンが無いゲームでは、触っていないスティックの傾きでも動きます
- Slate を通らない入力（機器の読み取りや、`PlayerController` へ直接届く入力）の不具合は見つけられません

## License

MIT License
