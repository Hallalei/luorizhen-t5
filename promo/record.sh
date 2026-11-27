#!/bin/bash
# 宣发片里的游戏画面插入镜头：用电脑版 df 无头逐帧录，存到 promo/work/frames/<段>/f%04d.bmp（480×320）。
# 游戏每帧算 16 毫秒，隔一帧存一张，约等于 30 帧/秒。分镜见 分镜.md。
# 用法：bash promo/record.sh [df 的路径]   默认 ./build/df
set -e
cd "$(dirname "$0")/.."
DF=${1:-./build/df}
OUT=promo/work/frames
rec() { # rec 段名 帧数 参数…
  local seg=$1 n=$2; shift 2
  rm -rf "${OUT:?}/${seg:?}"; mkdir -p "$OUT/$seg"
  "$DF" "$@" --frames "$n" --seq 0:2 --shot "$OUT/$seg/f%04d.bmp" > /dev/null
  echo "$seg: $(ls "$OUT/$seg" | wc -l | tr -d ' ') 张"
}

# 打赢擂主老灯：「胜利！」砸下来，赏金数上去
rec win 300 --at gym1:5,5 --reward win:5
# 第五枚星章边转边落，飞进槽，凑满 5 / 5
rec badge 300 --at gym1:5,5 --reward badge:4
# 收服新伙伴：3D 恐龙转着亮相
rec dino 300 --at route1:6,9 --reward dino:14
