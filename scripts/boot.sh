#!/bin/sh
BASE=/etc/config/camera-manager
RUN=/tmp/camera-manager
mkdir -p "$RUN"
# Keep the boot entry point executable even if a manual copy lost the mode.
chmod 700 "$BASE/boot.sh" 2>/dev/null
# Keep a known-good copy so an incomplete deploy cannot leave no entry point.
if [ ! -f "$BASE/boot.sh.good" ]; then
 cp "$BASE/boot.sh" "$BASE/boot.sh.good" 2>/dev/null
 chmod 700 "$BASE/boot.sh.good" 2>/dev/null
fi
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
# Time: use a valid RTC first (warm reboot), then keep retrying NTP.
(
  LOG="$RUN/time-sync.log"
  : > "$LOG"
  y=$(hwclock -r 2>/dev/null | awk '{print $5}')
  case "$y" in
   20[2-9][0-9])
    hwclock -s 2>/dev/null && echo "$(date) system time from RTC ($y)" >> "$LOG"
    ;;
  esac
  while :; do
    if timeout 20 ntpd -q -p 0.pool.ntp.org -p 1.pool.ntp.org -p 2.pool.ntp.org >/dev/null 2>&1; then
      hwclock -w 2>/dev/null
      echo "$(date) NTP OK; RTC written" >> "$LOG"
      sleep 21600
    else
      echo "$(date) NTP unavailable; retry in 5 min" >> "$LOG"
      sleep 300
    fi
    [ "$(wc -c < "$LOG" 2>/dev/null || echo 0)" -gt 65536 ] && { tail -n 80 "$LOG" > "$LOG.tmp"; mv -f "$LOG.tmp" "$LOG"; }
  done
) </dev/null >/dev/null 2>&1 &
# Do not let a recording fault stay latched while recording is deliberately off.
(
  while :; do
    sleep 20
    en=$(sed -n 's/^ENABLED=//p' "$BASE/settings.conf" 2>/dev/null)
    f=$(sed -n 's/^FAULTS=//p' "$BASE/monitor-state" 2>/dev/null)
    case "$f" in ''|*[!0-9]*) f=0 ;; esac
    if [ "$en" = "0" ] && [ $((f & 128)) -ne 0 ]; then
      printf 'FAULTS=%d\n' "$((f - 128))" > "$BASE/monitor-state"
      /bin/rm -f "$RUN/guardian-budget"
      for a in "$BASE"/alerts/*.txt; do
        [ -f "$a" ] && grep -Eq 'Recording or snapshot|Recording or snapshot' "$a" && /bin/rm -f "$a"
      done
      p=$(pidof guardian 2>/dev/null)
      [ -n "$p" ] && kill $p 2>/dev/null
      echo "$(date) false recording fault cleared while recording is off" >> "$RUN/guardian-guard.log"
    fi
  done
) </dev/null >/dev/null 2>&1 &
# Hotspot/station watchdog: kick wpa_supplicant and DHCP when the station has no address.
(
  while :; do
    sleep 30
    [ -f "$BASE/network.pending" ] && continue
    ip=$(ifconfig wlan0 2>/dev/null | sed -n 's/.*inet addr:\([0-9.]*\).*/\1/p')
    [ -n "$ip" ] && continue
    echo "$(date) no wlan0 address; reconnecting" >> "$RUN/network-watchdog.log"
    if ! pidof wpa_supplicant >/dev/null 2>&1; then
      [ -s /tmp/wpa.conf ] && wpa_supplicant -B -iwlan0 -Dnl80211 -c/tmp/wpa.conf >/dev/null 2>&1
    else
      wpa_cli -iwlan0 reconnect >/dev/null 2>&1
      wpa_cli -iwlan0 scan >/dev/null 2>&1
    fi
    sleep 5
    if ! pidof udhcpc >/dev/null 2>&1; then
      udhcpc -i wlan0 -n -q -t 8 >/dev/null 2>&1
    fi
    [ "$(wc -c < "$RUN/network-watchdog.log" 2>/dev/null || echo 0)" -gt 32768 ] && { tail -n 50 "$RUN/network-watchdog.log" > "$RUN/network-watchdog.log.tmp"; mv -f "$RUN/network-watchdog.log.tmp" "$RUN/network-watchdog.log"; }
  done
) </dev/null >/dev/null 2>&1 &
(
  first=1
  while :; do
    sleep 60
    if [ -s "$BASE/root.shadow" ]; then
      if ! cmp -s "$BASE/root.shadow" /etc/config/shadow; then
        if cp "$BASE/root.shadow" /etc/config/shadow 2>/dev/null; then
          chmod 600 /etc/config/shadow
          echo "$(date) root shadow re-applied" >> "$RUN/root-guard.log"
        fi
      fi
    fi
    if [ "$first" = 1 ]; then
      echo "Internal startup completed." >> "$RUN/boot.log"
      first=0
    fi
  done
) </dev/null >/dev/null 2>&1 &
(
  # The guardian may live on the SD card when /etc/config is too tight.
  guardian=
  i=0
  while [ $i -lt 120 ]; do
    if [ -x "$BASE/guardian" ]; then
      guardian="$BASE/guardian"
      break
    fi
    if [ -x /mnt/camera-project/guardian ]; then
      guardian=/mnt/camera-project/guardian
      break
    fi
    sleep 1
    i=$((i + 1))
  done
  [ -n "$guardian" ] || exit 0
  while [ -x "$guardian" ]; do
    "$guardian"
    sleep 10
  done
) </dev/null >> "$RUN/guardian-start.log" 2>&1 &
touch "$RUN/booted"
exit 0
