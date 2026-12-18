vgmM5 Project 添付ソース保存台帳
保存日: 2026-12-18 JST
対象: 2026-07-30に本プロジェクトへ添付されていた21ソースの調査結果。
注意: 歴史資料であり、現在のmain/Cardputer FIX9/Tab5 R68/AtomS3Rの実行ソースを置換しない。このディレクトリはPlatformIOのsrcには含めない。
上記8ファイルは既存mainのソースblobと一致せず、2026-12-18に独立してGit管理に追加した。
GitHub Filesのテキスト抽出経由のため保存時に改行がCRLFからLFへ統一されている。ソースの内容は保持しているが旧バイト列/元のGit blob SHAと完全一致と断言しない。
元データ: ユーザーが本Projectに添付したファイル。音楽VGMやWAV、機器の認証情報、BINは含めない。

このフォルダに保存済み:
fm_engine.c         元git-hash-object b3e0028f3432019cf0e3d4d55518fb3a3bb44fbc
pcm_engine.c        元git-hash-object 79e87a2020ac33c04794bd42f1b291f4b28775aa
filer.cpp           元git-hash-object 10bf39fac5082e778771785156fd5a759ba3e5b8
mdx_engine.cpp      元git-hash-object 778331efc65b7a5da89599c891eb33fd4b08ff46
scc_engine.c        元git-hash-object 9c294d042dca544fd97306b95be34bdce49ce0d4
ssg_engine.c        元git-hash-object c23f05a68a5da58e7723634bb3ea3950a4496a05
vgm_engine.h        元git-hash-object 3c8905e6a68de7271787d2a5915916b9bfbcef1f
platformio.ini      元git-hash-object 2e793760cdf41bb65205f22db5a9e89439a40296

添付物のうち、正確に同一Git blobが2026-12-18のmain既存ツリーで確認できた13ファイル:
adpcm.c             src/adpcm.c / cardputer/src/adpcm.c       SHA 45f5a878878dcca14211dc54b0f3433cd875b43f
lzx.c               src/lzx.c / cardputer/src/lzx.c           SHA 71557e47b304ed52f296540b3b06d5e1e767e806
mdx_adpcm.c         src/mdx_adpcm.c / cardputer/src/mdx_adpcm.c SHA ac4687716e41be4cb2344b07cd0cb4883f00b2da
mdx_driver.c        tab5/firmware/src/mdx_driver.c          SHA 4e2c225ca165e6e2dce71be88034acada3b8614d
mdx_fm.c            src/mdx_fm.c / cardputer/src/mdx_fm.c     SHA f4df6b1990581a485040e693c58ca98e35ddbeea
mdx_timer.c         src/mdx_timer.c / cardputer/src/mdx_timer.c SHA 4fc6e80154a13a1ebdf6433228b8b6cc7de5f9d3
psg_engine.c        lib/vgmM5lib/src/psg_engine.c / tab5/firmware/src/psg_engine.c SHA 57ade2cd218c69af954a76f6a0aa92c3e3544d41
cache_manager.hpp   tab5/firmware/src/cache_manager.hpp     SHA 476b9bd3713d6caf84650369e79d00c75d8be62f
cloud_db.hpp        tab5/firmware/src/cloud_db.hpp          SHA e972413af52f848d15278354c7b2a826e384ae61
composer_sort.hpp   tab5/firmware/src/composer_sort.hpp     SHA 22ed58fbd2dc371c01f11a80d5fbf638057c049a
filer.hpp           tab5/firmware/src/filer.hpp             SHA fe5747d4791da24bf6132366d695db947d8cc3c9
mdx_engine.hpp      src/mdx_engine.hpp / cardputer/src/mdx_engine.hpp SHA 929004bb703b2606254530c87bad47959346a193
wifi_manager.hpp    src/wifi_manager.hpp / cardputer/src/wifi_manager.hpp SHA 7f6d692e42288ac78c474e13b90a06c1be5f842a

上記21ファイル以外もmain/各dev branchに全機種の実装ソースがある。現在の正本/ブランチはルート handoff.txt、backlog.txt、source_manifest.txtを参照。
