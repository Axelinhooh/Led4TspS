#!/bin/sh
# Led4TspS - LED Controller for TrimUI Smart Pro S (TG5050)
# by Axelinho-Oh

ETC_DIR="/mnt/SDCARD/System/etc"
START_DIR="/mnt/SDCARD/System/starts"
CONFIG_FILE="$ETC_DIR/led_config.sh"
START_FILE="$START_DIR/led_start.sh"

mkdir -p "$ETC_DIR"
mkdir -p "$START_DIR"

if [ ! -f "$CONFIG_FILE" ]; then
cat > "$CONFIG_FILE" << 'CFGEOF'
#!/bin/sh
while true; do
    CS="0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF 0000FF "
    echo "$CS" > /sys/class/led_anim/effect_rgb_hex_l
    echo 4 > /sys/class/led_anim/effect_l
    echo -1 > /sys/class/led_anim/effect_cycles_l
    echo "$CS" > /sys/class/led_anim/effect_rgb_hex_r
    echo 4 > /sys/class/led_anim/effect_r
    echo -1 > /sys/class/led_anim/effect_cycles_r
    echo "0000FF " > /sys/class/led_anim/effect_rgb_hex_m
    echo 4 > /sys/class/led_anim/effect_m
    echo -1 > /sys/class/led_anim/effect_cycles_m
    echo 1 > /sys/class/led_anim/effect_enable
    sleep 0.05
done
CFGEOF
chmod +x "$CONFIG_FILE"
fi

if [ ! -f "$START_FILE" ]; then
cat > "$START_FILE" << 'STARTEOF'
#!/bin/sh
sleep 5
kill $(pgrep -f led_config) 2>/dev/null
/mnt/SDCARD/System/etc/led_config.sh &
STARTEOF
chmod +x "$START_FILE"
fi

kill $(pgrep -f led_config) 2>/dev/null
sleep 0.8
cd "$(dirname "$0")"
chmod +x led4tsps
./led4tsps
