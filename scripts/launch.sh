#!/bin/sh
if [ -f /etc/config/camera-manager/enabled ]; then
 read now rest < /proc/uptime
 now=${now%%.*}
 attempts=0
 last=0
 [ -r /tmp/camera-manager/launch-window ] && read last attempts < /tmp/camera-manager/launch-window
 case "$last:$attempts" in *[!0-9:]*|:*) last=0; attempts=3 ;; esac
 [ "$((now - last))" -gt 120 ] && attempts=0
 echo "$now $((attempts + 1))" > /tmp/camera-manager/launch-window
 if [ "$attempts" -lt 3 ]; then
  export LD_PRELOAD=/etc/config/camera-manager/events.so
 else
  echo "Extension disabled after rapid repeated startup failures." >> /tmp/camera-manager/boot.log
 fi
fi
exec /tmp/camera-manager/anyka_ipc "$@"
