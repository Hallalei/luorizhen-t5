# duck-frontier-t5 · 落日镇掌机版

把 duck-frontier（落日镇：西部小镇、鸭子镇民、恐龙伙伴）用 C 重写，跑在涂鸦 T5AI-Board 加官方 3.5 寸触摸屏上。离线单机，只用触屏。方案和进度见 [docs/方案.md](docs/方案.md)。

**只想玩**：到 [Releases](../../releases) 下载固件压缩包，里面的 README.txt 写了怎么用 tyutool 烧进板子。烧完插电就能玩，不用联网。

20 张地图都能走到：落日镇、合院、酒窖、后山、西河、南渡、东门外的野地、矿洞，坐火车能到白盐湾和千层峡口。镜头跟着鸭子走；点地面寻路，按住朝手指方向走，点镇民走过去说话，点路牌、门、床走过去看。剧情按原版脚本跑：找棉婶挑第一只小恐龙、教学战、驯龙客、擂台、星章、火车、商店。野外草丛里会碰到野生恐龙，驯龙客看见你会过来挑战。对战是触屏回合制：使招、行囊、换龙、撤退，能甩套索收伙伴、升级、学招、长形态，输了回驿站歇一觉。还没有存档：关机就从头开始。

## 目录

| 位置 | 内容 |
|---|---|
| `core/` | 游戏核心，纯 C99，不碰硬件。对外只有 `df_core.h`（每帧一次 `df_frame`）和 `df_present.h`（放大旋转、触点换算） |
| `core/data/` | 地图、台词、恐龙和招式、剧情脚本，C 文件。由 `tools/export-*.mjs` 从 `port-src/` 导出 |
| `core/gen/` | `tools/png2c.py`、`tools/font2c.py` 生成的素材和字库数组，不进仓库，构建时自动生成 |
| `host-sdl/` | 电脑版平台层：SDL2 开窗口玩，或不开窗口截图 |
| `host-t5/` | 板子平台层：TuyaOpen 应用 |
| `tools/png2c.py` | 把 `assets/img/` 的索引色 PNG 转成 C 数组 |
| `tools/font2c.py` | 从 `assets/font/fusion-pixel-12px.bin` 挑出游戏文字用到的字转成 C；换字体时加 `--bake` 重烘 .bin（要 Pillow、fontTools、brotli） |
| `tools/export-maps.mjs`、`tools/export-talk.mjs` | 一次性把 `port-src/` 的地图、台词导出成 `core/data/` 的 C，之后直接改 C |
| `tools/export-dinos.mjs` | 恐龙、招式、对战道具、驯龙客、遭遇表、对战文字 → `core/data/dinos.c`。玩家看得到的字里有不该出现的公司名就报错 |
| `tools/export-story.mjs` | 原版剧情脚本树摊平成一串指令 → `core/data/story.c`，`core/src/script.c` 一条条跑 |
| `tools/battle-diff/` | 对战规则对照测试：同一个种子 C 和 JS 各打一遍，逐条事件比（`node tools/battle-diff/run.mjs`） |
| `tools/story-test/` | 114 段剧情脚本强队、弱队各跑一遍，再自动打 41 场仗，查有没有卡住（`build/storytest 1`、`build/storytest 0`） |
| `assets/` | 美术和字体，duck-frontier `8d91b70` 的快照 |
| `port-src/` | duck-frontier 的 JS 原文快照，只读，翻译时对照 |
| `docs/设计/` | duck-frontier 的五份设计文档快照 |
| `references/` | 对照用的开源项目，只读，不进仓库 |

## 电脑版

要 cmake、ninja、SDL2（`brew install cmake ninja sdl2`）。

```bash
cmake -S . -B build -G Ninja && cmake --build build
```

```bash
./build/df
```

`--rot 90` 模拟竖着的板子屏。不开窗口截图（帧号从 0 数，每帧算 16 毫秒，坐标是屏幕像素）。`--tap 帧:x,y` 点一下，`--hold 起-止:x,y` 按住不放，`--time 21:30` 开局把钟拨到晚上，`--at b1:9,6` 开局把鸭子放到哪张图的哪一格：

```bash
./build/df --shot out.bmp --frames 120 --tap 2:400,272
```

```bash
./build/df --shot out.bmp --frames 150 --hold 2-140:470,300
```

```bash
./build/df --time 11:00 --at b1:9,6 --shot out.bmp --frames 300 --tap 2:80,30
```

`--fight w:恐龙编号:等级`（或 `t:驯龙客编号:0`）开局直接开打，`--party 8` 先给一队 8 级的伙伴和几样道具，看对战画面用：

```bash
./build/df --party 8 --fight w:5:6 --shot out.bmp --frames 300 --tap 50:240,270 --tap 262:265,240
```

## 板子

用 [TuyaOpen](https://github.com/tuya/TuyaOpen) 构建，先照它的文档装好 T5AI 平台和工具链。新旧版 SDK 的屏幕选项名字不一样，`host-t5/app_default.config` 两个都写了。

```bash
cd TuyaOpen && . ./export.sh
```

```bash
cd luorizhen-t5/host-t5 && tos.py build
```

固件在 `host-t5/dist/duck_frontier_t5_1.0.0/`（不进仓库）。插上板子烧录、看串口：

```bash
tos.py flash
```

```bash
tos.py monitor
```

串口每 5 秒打一行 `fps=… game=…ms present=…ms flush=…ms heap=…`。画面方向和触点方向在 `host-t5/src/main.c` 开头的 `DF_ROT`、`DF_TP_FLIP_X`、`DF_TP_FLIP_Y` 里调。

## 许可证

代码和美术都用 [MIT](LICENSE)。字体是 TakWolf 的 Fusion Pixel Font，用 SIL OFL 1.1，许可证原文在 [assets/font/OFL.txt](assets/font/OFL.txt)。
