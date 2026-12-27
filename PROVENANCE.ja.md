# Typing-Aware AML の出典とライセンス

[English](PROVENANCE.md) · [日本語 README](README.ja.md) · [しくみと開発手順](DEVELOPMENT.ja.md)

Typing-Aware AML は、[ZMK v0.3.0（edf5c08）][zmk] を基準に開発した外部モジュールです。カーソルの移動量から起動を判定する処理や、文字入力の最初の1文字を守る処理、手動で有効にしたレイヤーを自動解除しないしくみは、本モジュール用に実装しました。

## ZMK から取り入れたコードと試験用の設定

| ファイル | 原典と変更内容 |
| --- | --- |
| [port/position.c](port/position.c) | [標準 AML の `position_is_excluded()`][search] をもとに、押したキーが解除の対象外かどうかを調べる処理を32ビットの位置番号に対応させました。 |
| [試験用キーマップ](checks/native/native_posix_64.keymap) | [標準 AML の物理位置による解除試験][keymap] をもとに、レイヤーを解除して文字を入力する場合と、クリックする場合を確認できるように、キーの割り当てと入力の順番を変更しました。 |
| [シミュレーターの設定](checks/native/native_posix_64.conf) | [同じ試験の設定ファイル][conf] にライセンス表示を追加しました。設定内容は原典と同じです。 |

## 参考にした実装と開発の経緯

- **ZMK**　[キーの割り当てを決める処理][keys]、[ボタンの押下・解放を反映する順番][buttons]、[同じボタンが複数回押されたときの処理][hid] を参考にしました。モジュールの構成は[公式テンプレート][template]を参考にし、入力処理の2つの引数には ZMK の[標準の定義][params]を使っています。
- **QMK**　マウス操作を続けている間はレイヤーを維持し、文字入力に移るときに解除するという使い心地を参考にしました。動作の照合には [QMK 0.29.0 の公式ドキュメント][qmk] を使いました。
- **操作の参考**　マウス操作から文字入力に戻るタイミングを考える際に、[魚住惇さんの Keyball39 に関する記事](https://kodawari.substack.com/p/keyball39)を参考にしました。
- **[ZEN](https://github.com/E24-GH/zen-keyboard)**　ZEN での試作を通して、マウス操作から文字入力に戻るときの使い心地を検討しました。実機検証用の連携処理は ZEN 側で管理しています。

## ライセンスの適用範囲

本モジュールで新たに作成した部分には [MIT ライセンス](LICENSE) を適用しています。モジュール一式を再配布する際は、`LICENSE` と次の著作権表示・許諾文を一緒に残してください。

- [ZMK-MIT.txt](ZMK-MIT.txt) — Copyright (c) 2020 The ZMK Contributors（[ZMK 本体の原文][license]）
- [ZMK-2024-MIT.txt](ZMK-2024-MIT.txt) — Copyright (c) 2024 The ZMK Contributors（[公式テンプレートの原文][license24]。標準 AML のソースにも同じ表示があります）

組み込み先のファームウェアを配布する場合は、ZMK、[Zephyr][zephyr]、キーボード固有のコードなど、組み込んだ各ソフトウェアのライセンスも確認してください。

[zmk]: https://github.com/zmkfirmware/zmk/tree/edf5c0814fd3ea202e43aad2d68fd32e882a518c
[search]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/pointing/input_processor_temp_layer.c#L45-L59
[keymap]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/tests/pointing/mouse-move/processors/temp_layer/2a-deactivate-layer-position-trigger/native_posix_64.keymap
[conf]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/tests/pointing/mouse-move/processors/temp_layer/2a-deactivate-layer-position-trigger/native_posix_64.conf
[keys]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/keymap.c#L688-L739
[buttons]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/pointing/input_listener.c#L294-L320
[hid]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/src/hid.c#L376-L415
[template]: https://github.com/zmkfirmware/zmk-module-template/blob/4a06cfb728411b01a9b789ba4281f5b4ad24dd4d/zephyr/module.yml
[params]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/app/dts/bindings/input_processors/ip_two_param.yaml
[qmk]: https://github.com/qmk/qmk_firmware/blob/75a037d2f0f9c54bad8e2f68ae82134559c92f22/docs/features/pointing_device.md?plain=1#L719-L723
[zen]: https://github.com/E24-GH/zen-keyboard/blob/bfb60f8fdc39f99bc2d32a72595e2cb44742d70b/drivers/zen_input_processor/src/zen_input_processor_auto_mouse.c#L1-L10
[license]: https://github.com/zmkfirmware/zmk/blob/edf5c0814fd3ea202e43aad2d68fd32e882a518c/LICENSE
[license24]: https://github.com/zmkfirmware/zmk-module-template/blob/4a06cfb728411b01a9b789ba4281f5b4ad24dd4d/LICENSE
[zephyr]: https://github.com/zmkfirmware/zephyr/blob/dacab4875df72109b96cc8977547a0dc04875bcd/LICENSE
