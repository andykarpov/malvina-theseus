#!/bin/sh
# Игра в эмуляторе, мышью. run.sh [ru|en] [script|levels]: стол или все головоломки; кадры build/scene-<что>-<язык>/*.png
set -e
cd "$(dirname "$0")/../.."
SDK=$(realpath "${SDK:-../karabas-go-core-malvina/sdk}")
make -s image SDK="$SDK" >/dev/null
L=${1:-ru} S=${2:-script}
D=build/scene-$S-$L
mkdir -p $D; rm -f -- $D/*.png
export MTOOLS_SKIP_CHECK=1
cp build/system.img $D/disk.img; cp build/sd2.img $D/sd2.img                 # игра только на карте, как после «Каталога программ»
if mdir -b -/ -i $D/disk.img :: | grep -i theseus; then echo "FAIL: игра в образе системы"; exit 1; fi
mtype -i $D/disk.img ::System/Settings/locale.cfg | sed "s/^lang = .*/lang = $L/" > $D/locale.cfg
mcopy -o -i $D/disk.img $D/locale.cfg ::System/Settings/locale.cfg
echo "run = /disk/Programs/Terminal.mvx" > $D/autostart.cfg
mcopy -o -i $D/disk.img $D/autostart.cfg ::System/Settings/autostart.cfg
END=$(python3 tests/scene/$S.py "$SDK/tools/typekeys.py" 2>&1 >$D/keys.txt)
(cd $D && timeout 280 "$SDK/../src/emu/build/malvina-emu" --rom "$SDK/../build/sdk/loader.rom" --disk disk.img --sd2 sd2.img \
	--frames $END --script keys.txt --midi midi.txt --wav sound.wav --quiet > emu.log 2>&1) || { tail $D/emu.log; exit 1; }
if grep -i 'panic\|illegal\|crash' $D/emu.log; then exit 1; fi
CFG=$(mtype -i $D/sd2.img ::malvina/Settings/theseus.cfg | tr -d '\r')
python3 tests/scene/sound.py $D/midi.txt $D/sound.wav docs/music/table.mid
if [ $S = levels ]; then
	echo "$CFG" | grep -q '^puzzles = 16777215$' || { echo "FAIL: решены не все головоломки: $CFG"; exit 1; }
	cmp $D/p10-new.png $D/p-back.png || { echo 'FAIL: «Вернуть стенки» вернула не всё'; exit 1; }
else
	cmp $D/14-stop1.png $D/14-stop2.png || { echo 'FAIL: после «Стоп» что-то движется'; exit 1; }
	cmp -s $D/02-step0.png $D/02-step2.png && { echo 'FAIL: «Шаг» ничего не двигает'; exit 1; }
	cmp -s $D/07-hover.png $D/08-wall.png && { echo 'FAIL: стенка не ставится'; exit 1; }
	cmp $D/15-left.png $D/17-again.png || { echo 'FAIL: второй запуск показывает другой стол'; exit 1; }
	cmp -s $D/17-again.png $D/18-forgot.png && { echo 'FAIL: «Забыть всё» ничего не меняет'; exit 1; }
	echo "$CFG" | grep -q '^music = 40$' && echo "$CFG" | grep -q '^sounds = 50$' || { echo "FAIL: громкость не сохранена: $CFG"; exit 1; }
fi
echo "scene $S $L OK, $END кадров"
