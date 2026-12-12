# PsyRoller — psytrance bass synth (VST3 / AU / Standalone)

サイトランスのローリングベース専用のモノシンセ。ホストのテンポに同期した16分ロール（キックの位置を自動で空ける）を内蔵しているので、鍵盤を1つ押さえるだけで「ドゥルルル」が鳴ります。

## 機能

| セクション | 内容 |
|---|---|
| OSCILLATOR | Sine → Tri → Saw → Square をなめらかにモーフ（Serum の WT Position 的な操作）、Warp（位相ベンド）、Octave/Semi、Sub（1オクターブ下のサイン）、Click（アタックのノイズ） |
| PITCH ENV | アタックの「ピュッ」（最大48半音、0.5〜80ms） |
| FILTER | 24dB ゼロディレイ・ラダー LPF。Resonance、Env Amount（±）、Drive、Key Track |
| FILTER ENV / AMP ENV | ADSR。キレのある指数カーブ |
| DRIVE | Soft / Hard / Fold / Tube、Amount、Mix |
| ROLL SEQUENCER | ホスト同期。パターン8種（Full-On `-xxx`、Prog `--x-`、Gallop `-xx-`、16th、Octave Jump、Triplet など）、Gate、Swing、Phase Reset、Glide |
| MASTER | モノ出力、Low Cut（30Hz前後でDCや超低域を整理）、Volume |

- 音声は4倍オーバーサンプリングで処理（エイリアス対策）
- プリセット9種：Classic Full-On / Prog Offbeat Thump / Dark Forest Gallop / Goa Acid Squelch / Octave Jumper / Triplet Hi-Tech / Twisted Bounce / Sub Rumble ほか
- ROLL をオフにすると普通のモノシンセ（レガート＋グライド）として使えます

## 使い方のコツ

1. DAW のテンポを 138〜150 に。キックは4つ打ちで別トラックに置く
2. PsyRoller のトラックで 1 小節ぶん長いノート（例：F1〜A1）を置く → 自動でロールします
3. 再生していない時に鍵盤を押しても内部クロックで鳴るので音作りしやすい
4. キックとの噛み合わせは **Gate**（短め＝タイト）と **Amp Decay**、低域の太さは **Sub** と **Cutoff** で

## ビルド方法

### いちばん簡単：GitHub Actions（Windows / Mac を自動ビルド）
1. このフォルダを GitHub の新しいリポジトリに push
2. 「Actions」タブ → 最新の実行 → 下の Artifacts から `PsyRoller-Windows` / `PsyRoller-macOS` をダウンロード
3. `PsyRoller.vst3` をプラグインフォルダへコピー
   - Windows: `C:\Program Files\Common Files\VST3\`
   - Mac: `~/Library/Audio/Plug-Ins/VST3/`（AU は `~/Library/Audio/Plug-Ins/Components/`）
   - Mac は署名なしなので、初回にターミナルで  
     `xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/PsyRoller.vst3`

### 手元でビルド
CMake 3.22 以上と C++17 コンパイラ（Windows: Visual Studio 2022 / Mac: Xcode）が必要です。JUCE は自動でダウンロードされます。

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

成果物は `build/PsyRoller_artefacts/Release/` に出ます。

## ライセンスについて
JUCE 8 を使っています。個人で使う分には問題ありませんが、配布・販売する場合は JUCE のライセンス（AGPLv3 か商用ライセンス）に従ってください。
