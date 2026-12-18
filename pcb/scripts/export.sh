set -e
P=kicad/affiche_led_esp32.kicad_pcb
rm -rf gerber && mkdir -p gerber jlc
kicad-cli pcb export gerbers -o gerber/ -l F.Cu,B.Cu,F.Paste,B.Paste,F.Silkscreen,B.Silkscreen,F.Mask,B.Mask,Edge.Cuts --no-x2 $P >/dev/null
kicad-cli pcb export drill -o gerber/ --format excellon --excellon-separate-th --generate-map --map-format gerberx2 $P >/dev/null
rm -f jlc/GERBER_affiche_led_esp32_v3.zip; (cd gerber && zip -q ../jlc/GERBER_affiche_led_esp32_v3.zip *)
kicad-cli pcb export svg -o /tmp/top.svg -l F.Cu,F.Silkscreen,F.Mask,Edge.Cuts --page-size-mode 2 --exclude-drawing-sheet $P >/dev/null
kicad-cli pcb export svg -o /tmp/bot.svg -l B.Cu,B.Silkscreen,Edge.Cuts --mirror --page-size-mode 2 --exclude-drawing-sheet $P >/dev/null
for f in top bot; do rsvg-convert -w 1600 -b white /tmp/$f.svg -o /tmp/$f.png; done
cp /tmp/top.png jlc/apercu_pcb_v3_dessus.png; cp /tmp/bot.png jlc/apercu_pcb_v3_dessous.png
ls gerber
