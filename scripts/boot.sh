#!/bin/sh
BASE=/etc/config/camera-manager
RUN=/tmp/camera-manager
mkdir -p "$RUN"
[ -f "$RUN/booted" ] && exit 0
"$BASE/webd" --recover-network
cp "$BASE/factory.ini" /tmp/_ak39_factory.ini
if [ -f "$BASE/enabled" ]; then
 if [ -s "$BASE/video-hw.ini" ]; then
  if mount --bind "$BASE/video-hw.ini" /usr/local/_ht_hw_settings.ini; then
   # service.sh also copies this source at boot; keep the effective INI correct
   # if this device-specific hook runs after that copy instead of before it.
   if ! cmp "$BASE/video-hw.ini" /etc/config/_ht_hw_settings.ini >/dev/null 2>&1; then
    if cp -f "$BASE/video-hw.ini" /etc/config/_ht_hw_settings.ini.new &&
       cmp "$BASE/video-hw.ini" /etc/config/_ht_hw_settings.ini.new &&
       chmod 600 /etc/config/_ht_hw_settings.ini.new; then
     mv -f /etc/config/_ht_hw_settings.ini.new /etc/config/_ht_hw_settings.ini || echo "Effective video configuration unavailable." >> "$RUN/boot.log"
    else
     rm -f /etc/config/_ht_hw_settings.ini.new
     echo "Video configuration copy failed." >> "$RUN/boot.log"
    fi
   fi
  else
   echo "Video quality override unavailable." >> "$RUN/boot.log"
  fi
 fi
 magic=$(dd if=/usr/bin/anyka_ipc bs=4 count=1 2>/dev/null | od -An -tx1)
 case "$magic" in
  *"7f 45 4c 46"*)
   touch "$RUN/anyka_ipc"
   if mount --bind /usr/bin/anyka_ipc "$RUN/anyka_ipc"; then
    mount --bind "$BASE/launch.sh" /usr/bin/anyka_ipc
   fi
   ;;
  *) echo "Original camera executable unavailable; extension left untouched." >> "$RUN/boot.log" ;;
 esac
fi
"$BASE/webd" </dev/null >> "$RUN/web.log" 2>&1 &
(
 sleep 60
 if [ -f "$BASE/root.shadow" ]; then
  cp "$BASE/root.shadow" /etc/config/shadow
  chmod 600 /etc/config/shadow
 fi
 echo "Internal startup completed." >> "$RUN/boot.log"
) </dev/null >/dev/null 2>&1 &
(
 while [ -x "$BASE/guardian" ]; do
  "$BASE/guardian"
  sleep 10
 done
) </dev/null >> "$RUN/guardian-start.log" 2>&1 &
touch "$RUN/booted"
exit 0
