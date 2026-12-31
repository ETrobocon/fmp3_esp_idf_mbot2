# CMakePresets.json の注記

`CMakePresets.json` の先頭にあったコメントを、そのまま移したものです。CMake 4.5 は、この中の `//` コメントを文法の誤りとして拒みます（4.0.3 は読めました）。
`CMakePresets.json` にはコメントを書かないでください。

```
手順2（正準切替・非破壊）: 5 seam 構成（S3-SMP/S3-esp/S3-BLE/LX6-SMP/LX6-wifi）の
CMake configure/build preset。実体は repo-root CMakeLists.txt（A1_CHIP × A1_VARIANT）。
根拠・golden sha256・再現手順は 非公開作業記録/20260720-fmp3-core-migration-followup/A1-progress.md。

esp/ble は依存ライブラリ（wpa/mbedtls/lwip/libbt_hal）を esp/lib/*_espidf* に
  事前生成しておくこと（esp/boot/build_{wpa_libs,mbedtls_tls,lwip_lib,bt_hal_lib}_espidf_*.sh）。
esp-15系ツールチェーン（xtensa-esp-elf esp-15.*）は実機ブートハング既知のため使わない。
  PATH は esp-14系を明示的に先頭へ置く（seam-base の環境変数 XTENSA_ESP_ELF_BIN/PATH）。
SOURCE_DATE_EPOCH=1500000000 は seam-base の environment で固定済み
  （banner の __DATE__/__TIME__ を安定させ、app_xip.bin のバイト再現性を保証する）。

2026-07-30 golden 一斉更新（`-fmacro-prefix-map` でソースパス非依存化）。
  退行ではない——`__FILE__` がリポジトリ相対に畳まれ .rodata の文字列が短くなったため
  全構成で値が動いた。判定基準は「旧 golden と一致」ではなく、異なる綴りのソースパスから
  建てて sha が一致すること。実測: 実体綴り／symlink 綴りは全 7 構成で一致
  （非公開作業記録/20260730-golden-path-independence/RESULT.md §3-1）。`cmake --preset` で
  golden 一致を実測できたのは 7 構成すべて（smp×2・ble＝§3-1／s3-m5＝別 PC §9-1／
  wifi 3 構成＝golden を採った PC で §10-1）。wifi を含む 3 構成（s3-wifi／lx6-wifi／
  s3-m5-wifi）は creds 依存——PC ローカルの esp/boot/wifi_credentials.sh（SSID/PASS）を
  バイナリに焼くので、creds が違う PC では 3 構成とも DIFF（退行ではない）。creds が
  同じなら MATCH する（「DIFF が正常」ではない）。NC（negative control）: 修正前は
  同じ構成が綴りごとに別値だった——これで cmake --preset が golden を再現できる
  （従来の罠は解消）。各 preset の description には
  この段落を繰り返さず、「旧値: <hex>」のみ個別に記録する。

使い方:
  cmake --preset seam-s3-smp && cmake --build --preset seam-s3-smp
  sha256sum build/seam-s3-smp/xip/app_xip.bin
```
