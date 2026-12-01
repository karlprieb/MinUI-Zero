#!/bin/sh

EMU_EXE=mgba
CORES_PATH=$(dirname "$0")

###############################

EMU_TAG=$(basename "$(dirname "$0")" .pak)
ROM="$1"
mkdir -p "$BIOS_PATH/$EMU_TAG"
mkdir -p "$SAVES_PATH/$EMU_TAG"
HOME="$USERDATA_PATH"
cd "$HOME"
# closed-loop governor clock bracket (kHz); see docs/thermal-governor-design.md
export MINARCH_FMIN=600000
export MINARCH_FMAX=1416000
# PT Shader screen effect: the handheld LCD it models (1=GB, 2=GBC, 3=GBA SP). tg5040 only, the
# MMP and h700 have no GPU stage to run it. Settings: .userdata/tg5040/pt-shader-MGBA.cfg (wins), then pt-shader.cfg.
export PT_GAME_SYSTEM="${PT_GAME_SYSTEM:-3}"
minarch.elf "$CORES_PATH/${EMU_EXE}_libretro.so" "$ROM" &> "$LOGS_PATH/$EMU_TAG.txt"
