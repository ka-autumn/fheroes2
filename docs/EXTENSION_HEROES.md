# 拡張勇者の素材の仕様

原作に無い勇者(拡張勇者)の画像を作成し、差し替える手順を示す。
いまの拡張勇者は、将軍の城で雇える**将軍の勇者**4人(源十郎、龍造、巴、不知火)で、仮の画像が入っている。
拡張ユニットの素材は[EXTENSION_MONSTERS.md](EXTENSION_MONSTERS.md)を参照する。画像の形式、透過と影、パレットの決まりは共通である。

素材は自作する。原作の画像を加工したもの、そのまま流用したものは使わない。

## 将軍の勇者の中身

| 項目 | 内容 |
|---|---|
| 勇者 | 源十郎(男)、龍造(男)、巴(女)、不知火(女)。英語の名前は`Genjuro`、`Ryuzo`、`Tomoe`、`Shiranui` |
| ID | `Heroes::GENJURO`～`Heroes::SHIRANUI`。本家の勇者のIDの末尾(`DEBUG_HERO`)に続けて取る |
| 初期の能力値 | 攻撃3、防御1、魔力1、知識1 |
| 能力値の伸び | 低いレベルは攻撃45・防御30・魔力15・知識10(%)、高いレベルは攻撃30・防御25・魔力25・知識20(%)。境目は10レベル |
| 初期の二次スキル | 弓術(基本)、統率(基本) |
| 初期の呪文 | 無し |
| 二次スキルの習得の重み | 騎士と同じ。ただし弓術4、統率6 |
| 隊長の能力値 | 攻撃1、防御1、魔力1、知識1 |
| 初期の部隊 | 将軍の種族のユニット1とユニット2(いまは農民と弓兵。侍は含まない) |

値は`src/fheroes2/game/game_static.cpp`の将軍の定義にある。
勇者の名前は`src/fheroes2/heroes/heroes.cpp`の名前の表にあり、日本語は`files/lang/ja.po`にある。

将軍の城の酒場は、最初の枠に将軍の勇者を出す。2番目の枠は、将軍のプレイヤーがいるゲームでだけ、将軍の勇者も候補になる。
将軍のプレイヤーがいないゲームでは、将軍の勇者は雇用候補に出ない。

## ファイルの置き場所

| 場所 | 内容 |
|---|---|
| `files/extension/shogun_hero/` | 素材の元ファイル(BMPとテキスト)。ここを編集する |
| `files/data/ja_extended.h2d` | 元ファイルを1つにまとめたファイル。**拡張ユニットの素材も同じファイルに入っている** |

`ja_extended.h2d`の置き場所、探索のされ方、欠けた場合の動作は拡張ユニットと同じである。
勇者の素材が欠けている場合や、定義に誤りがある場合は、ゲームは起動時に停止し、ログに理由を出力する。例:

```text
Invalid 'ja_extended.h2d' file: 'shogun_hero_layout.txt' is missing.
Invalid 'ja_extended.h2d' file: image 'shogun_hero_map_012.image' is missing or broken.
```

## 必要な画像

勇者4人が共有するものと、勇者ごとのものがある。

| ファイル名 | 枚数 | 大きさ | 内容 |
|---|---|---|---|
| `shogun_hero_portrait_<名前>.bmp` | 勇者ごとに1枚 | **101×93**(厳守) | 大きな肖像 |
| `shogun_hero_icon_<名前>.bmp` | 勇者ごとに1枚 | **30×22**(厳守) | 小さな肖像 |
| `shogun_hero_map_000.bmp`～`055.bmp` | 56枚(4人で共有) | 幅40以下・高さ55程度 | 冒険マップの勇者 |
| `shogun_hero_battle_001.bmp`～`019.bmp` | 19枚(4人で共有) | 幅60・高さ110程度 | 戦闘画面の勇者 |
| `shogun_captain_battle_001.bmp`～`010.bmp` | 10枚 | 幅40・高さ100程度 | 戦闘画面の隊長 |
| `shogun_hero_layout.txt` | 1つ | | 足元の位置の定義 |

`<名前>`は`genjuro`、`ryuzo`、`tomoe`、`shiranui`である。戦闘画面の勇者と隊長は`001`から始まる。
原作では`000`の画像をエンジンが使わないため、読み込まず、透明な1×1の画像で埋める。
冒険マップの勇者、戦闘画面の勇者、隊長は、勇者の人物ごとには描き分けず、将軍の勇者全員で共通になる。
将軍の種族の勇者は、原作の6種族と同様に、種族で1組の見た目を持つ。

画像の大きさは、肖像2種類だけが固定である。ほかの画像は、足元の位置さえ合っていれば大きさは自由である。

## 足元の位置の定義

`shogun_hero_layout.txt`に、1行に1項目で書く。`#`以降はコメントになる。値は画像の左上を原点とした画素の位置`x y`で、
**3項目とも必須**である。

| 項目 | 内容 | 仮の画像の値 |
|---|---|---|
| `map_foot` | 冒険マップの勇者の足元(人物の下端の中央) | `20 53` |
| `battle_hero_foot` | 戦闘画面の勇者の足元 | `29 110` |
| `battle_captain_foot` | 戦闘画面の隊長の足元 | `19 100` |

エンジンは、その位置が、原作の画像の足元の位置と一致するように表示する。
冒険マップの勇者は、56枚すべてで足元を同じ位置に描く(歩く間に人物が揺れないようにするため)。

## 描き方の決まり

* 形式は、アルファチャンネルを持つ32ビットのBMPとする。
* 人物は**右向き**(冒険マップは各方向)に描く。戦闘では、右側の勇者の表示のときにゲームが左右を反転する。
* 影は画像の中に描く。アルファ1～254の黒(RGBがすべて0)は影になる。
* 小さな肖像は、枠の中で(13, 5)の位置に表示される。

### 冒険マップの勇者(56枚)

原作の`KNGT32.ICN`と同じ並びである。勇者の向きと歩きの動きを、1つの方向ごとに9枚で描く。

| 番号 | 内容 |
|---|---|
| 000～008 | 上向き(後ろ姿)。9枚で歩く動きの1周 |
| 009～017 | 右上向き |
| 018～026 | 右向き |
| 027～035 | 右下向き |
| 036～044 | 下向き(正面) |
| 045～055 | 向きを変える動き(11枚) |

左向きは、ゲームが左右向きの画像を反転して表示する。旗と船に乗った姿は、原作の画像を共通で使う。

### 戦闘画面の勇者(`001`～`019`)

原作の`CMBTHROK.ICN`の騎士と同じ並びである。

| 番号 | 動き |
|---|---|
| 001 | 静止 |
| 002～005 | 落胆(002、003、004、005、004、005、004、003、002の順に表示) |
| 006～009 | 喜び(006、007、008、009、008、009、008、007、006の順に表示) |
| 010、011 | 呪文(全体)。010は戻りにも使う |
| 012、013 | 呪文(上の相手)。012は戻りにも使う |
| 014 | 呪文(下の相手) |
| 015～017 | 待機の動き |
| 018、019 | 待機の動き(2種類目) |

### 戦闘画面の隊長(`001`～`010`)

原作の`CMBTCAPK.ICN`と同じ並びである。

| 番号 | 動き |
|---|---|
| 001 | 静止、喜び、落胆 |
| 002～004 | 呪文(全体)。003、002は戻りの動き |
| 005、006 | 呪文(上の相手) |
| 007 | 呪文(下の相手) |
| 008、009 | 待機の動き |
| 010 | 待機の動き(2種類目) |

原作の隊長の`003`は、呪文の演出用の大きな画像である。仮の画像は他と同じ大きさの人物を入れている。

## 画面の対応

| 画像 | 表示される画面 | 現時点で表示されるか |
|---|---|---|
| 大きな肖像 | 勇者の情報、酒場の雇用などの画面 | ○ |
| 小さな肖像 | 勇者の一覧、城の勇者欄などの画面 | ○ |
| 冒険マップの勇者 | 冒険マップ | ○ |
| 戦闘画面の勇者 | 戦闘 | ○ |
| 戦闘画面の勇者(`shogun_hero_battle_001`) | プレイヤーの種族を示す画面の肖像 | ○ |
| 戦闘画面の隊長 | 将軍の城の戦闘(城の守備に隊長がいる場合) | ○ |
| 城の隊長の肖像(`CSTLCAPK`) | 城の画面の隊長の欄 | ✕ 原作の騎士の画像のまま(将軍の城の見た目を入れ替えるときに差し替える) |

## 差し替えて確認する手順

1. ツールを含めてビルドする。`h2dmgr`で画像を読み込むため、`ENABLE_IMAGE`も`ON`にする(`SDL2_image`と`libpng`が必要)。
   手順の例は[EXTENSION_MONSTERS.md](EXTENSION_MONSTERS.md)の「差し替えて確認する手順」を参照する。

   ```powershell
   cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DENABLE_TOOLS=ON -DENABLE_IMAGE=ON -DCMAKE_TOOLCHAIN_FILE="<vcpkgのフォルダ>\scripts\buildsystems\vcpkg.cmake" -DVCPKG_TARGET_TRIPLET=x64-windows
   ```

2. 原作のパレットを取り出す(コミットしない)。

   ```powershell
   .\build\extractor.exe C:\temp\agg "<原作のフォルダ>\DATA\HEROES2.AGG"
   ```

3. `files/extension/shogun_hero/`の画像と定義を編集する。
4. まとめたファイルを作り直す。**拡張ユニットの素材も同じファイルに入れる**ため、両方を指定する。
   片方だけを指定して作り直すと、もう片方の素材が欠けてゲームが起動しなくなる。

   ```powershell
   Remove-Item files\data\ja_extended.h2d, files\data\ja_extended.bak -ErrorAction Ignore
   ```

   ```powershell
   .\build\h2dmgr.exe combine files\data\ja_extended.h2d C:\temp\agg\HEROES2\kb.pal "files\extension\samurai\*.bmp" files\extension\samurai\samurai_anim.txt "files\extension\shogun_hero\*.bmp" files\extension\shogun_hero\shogun_hero_layout.txt
   ```

5. 実行ファイルのフォルダの`files\data\`へ`ja_extended.h2d`をコピーし、ゲームを起動し直す。コードの変更と再ビルドは不要。
6. デバッグビルドで、原作のデータがある環境なら、次のコマンドで確認用の画像を作成できる。
   原作の騎士の画像と、将軍の勇者の画像を並べて保存する(足元の位置、肖像の位置の確認用)。

   ```powershell
   .\build\fheroes2.exe --save-shogun-hero-images C:\temp\shogun_heroes.bmp
   ```

7. 画面で確認する。将軍のプレイヤーが入るゲームは、次のどちらかで用意する。
   * 将軍の勇者を雇用したセーブを、デバッグビルドの`--test-shogun-map <マップ> <セーブ>`で作成して読み込む
   * デバッグビルドの`--test-shogun-playthrough <マップ>`で自動プレイする

   確認する画面は、勇者の情報、勇者の一覧、城の酒場、冒険マップ(8方向の歩き)、戦闘(静止、呪文、喜び、落胆、待機)、
   将軍の城への攻撃(隊長)である。
8. 元ファイルと`ja_extended.h2d`を一緒にコミットする。

仮の画像は`script/tools/make_shogun_hero_placeholder_images.py`で作成した。
このスクリプトは元ファイルを上書きするので、本番の画像に差し替えた後は実行しない。

自動テスト(ctestの`extension_heroes`)が確認するのは、画像の枚数、肖像の大きさ、小さな肖像の置き場所までである。
足元の位置や見た目は確認しない。

## 勇者を追加する場合

1. `src/fheroes2/heroes/heroes.h`の勇者のIDの末尾(`HEROES_COUNT`の直前)に追加し、`isShogunHeroId()`の範囲と
   `numOfShogunHeroes`を更新する。
2. `heroes.cpp`の名前の表、`files/lang/ja.po`、`getHeroIdRangeForRace()`の範囲を更新する。
3. `icn.h`に肖像のICNのIDを追加し、`icn.cpp`の`getHeroPortraitIcnId()`と`game_assets.cpp`で読み込む。
4. `extension_heroes.cpp`の一覧に、IDと接頭辞を追加し、その勇者の2種類の肖像を用意する。
5. 古いセーブには追加した勇者がいないため、`AllHeroes`の読み込みで補う処理(`addShogunHeroes()`)が新しい勇者に対応していることを確認する。
6. 自動テスト(`--test-extension-heroes`、`--test-shogun-race`)を更新する。

## 本家の更新を取り込むときの注意

本家が勇者を追加すると、次の場所が衝突しやすい。

* `src/fheroes2/heroes/heroes.h`の勇者のIDの`enum`(本家の勇者のIDの末尾に続けて将軍の勇者を取っているため)
* `src/fheroes2/heroes/heroes.cpp`の`defaultHeroNames`、`getHeroIdRangeForRace()`、`AllHeroes::Init()`、`GetHeroForHire()`
* `src/fheroes2/agg/icn.cpp`の`getHeroPortraitIcnId()`
* `src/fheroes2/game/game_static.cpp`の種族ごとの定義の表(`factionProperties`)

本家が勇者を追加してIDがずれると、将軍の勇者のIDも変わる。このフォークで保存したセーブとマップの将軍の勇者のIDが、
本家の勇者を指すようになる。取り込みの後は、ctestの`shogun_race`と`extension_heroes`を実行する。
