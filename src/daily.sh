umask 077
cd /fs/sda1/opt/hmi/data/ID5/Plugins/SpeedCam || exit 10
test "$(uname -n)" = hu-omap || exit 11
test "$(cd /tmp && pwd -P)" = /fs/ram5 || exit 12
dir=/fs/ram5/speedcam-daily
mkdir "$dir" || exit 13
clear_daily(){
 (test ! -L "$dir" && cd "$dir" && test "$(pwd -P)" = /fs/ram5/speedcam-daily || exit 1
  for i in ./* ./.[!.]* ./..?*; do
   if test -e "$i" || test -L "$i"; then exit 1; fi
  done
  cd / && rm -r /fs/ram5/speedcam-daily)
}
trap clear_daily 0
trap 'exit 17' 1 2 15
ulimit -c 0 || exit 14
log=/fs/ram5/speedcam-daily.log
test ! -L "$log" && test ! -L "$log.old" || exit 15
(
echo DAILY_STARTED
session(){
empty(){
 for i in ./* ./.[!.]* ./..?*; do
  if test -e "$i" || test -L "$i"; then return 1; fi
 done
 return 0
}
leased=0
added=0
before=
target=160.48.199.120
iface=vlan73
lock=/tmp/idriver-kombi-demo.lock
cleanup(){
 trap '' 1 2 13 15
 if test "$added" = 1; then
  for attempt in 1 2 3; do
   cur=$(ifconfig "$iface") || continue
   if test "$cur" = "$before"; then break; fi
   ifconfig "$iface" inet "$target" -alias && break
  done
 fi
 if test -n "$before"; then
  if after=$(ifconfig "$iface") && test "$before" = "$after"; then echo NETWORK_RESTORED; else echo NETWORK_CHECK_FAILED; fi
 fi
 if test "$leased" = 1; then
  if (test ! -L "$lock" && cd "$lock" && test "$(pwd -P)" = /fs/ram5/idriver-kombi-demo.lock && empty && cd / && rm -r /fs/ram5/idriver-kombi-demo.lock); then echo LOCK_REMOVED; else echo LOCK_CHECK_FAILED; fi
 fi

}
trap cleanup 0
trap 'exit 25' 1 2 13 15
before=$(ifconfig "$iface") || exit 33
case "$before" in *"inet 160.48.199.119 "*) ;; *) exit 34;; esac
for idx in 1 2; do
 count=0
 for f in /dev/screen/*/dpy-$idx; do
  test -r "$f" || continue
  while IFS= read -r row; do
   case "$row" in
    *"window manager = "[1-9]*) count=$((count+1));;
    *"windows = (none)"*) ;;
    *"windows = "*) if test "$idx" = 2; then echo SECONDARY_BUSY; exit 35; fi;;
   esac
  done < "$f"
 done
 if test "$count" != 1; then echo MANAGER_UNCONFIRMED "$idx"; exit 36; fi
done
test ! -e /net/hu-jacinto/var/opt/sys/APIX_DRIVER_OFF || exit 37
test ! -e /net/hu-jacinto/var/opt/sys/APIX_DFE_1920 || exit 38
command -v arp >/dev/null 2>&1 || { echo NO_ARP_TOOL; exit 39; }
test "$(cd /tmp && pwd -P)" = /fs/ram5 || exit 20
mkdir "$lock" || exit 40
leased=1
all=$(ifconfig -a) || exit 41
case "$all" in *" $target "*) echo ADDRESS_IN_USE; exit 42;; esac
neighbor=$(arp -n "$target" 2>&1)
case "$neighbor" in
 *"no entry"*|*"No entry"*) ;;
 *) echo ADDRESS_NOT_CLEARED; exit 43;;
esac
trap '' 1 2 13 15
ifconfig "$iface" inet "$target" netmask 255.255.255.255 alias || exit 44
added=1
cur=$(ifconfig "$iface") || exit 45
case "$cur" in *" $target "*) ;; *) exit 46;; esac
case "$cur" in *"inet 160.48.199.119 "*) ;; *) exit 47;; esac

echo ACTIVE
./worker --daily config.ini
rc=$?
echo WORKER_EXIT=$rc
exit "$rc"
}
while test -x ./worker; do
 echo WAIT_MENU
 ./worker --wait || break
 (session)
 result=$?
 case "$result" in
  0) ;;
  33|34|36) echo WAIT_DISPLAY_OR_NETWORK; sleep 3 ;;
  *) echo SESSION_STOP="$result"; break ;;
 esac
done
echo DAILY_STOPPED
) 2>&1 | (
 count=0
 while IFS= read -r line; do
  if test "$count" = 0; then
   if test -f "$log"; then mv "$log" "$log.old" || exit 18; fi
   : > "$log" || exit 19
  fi
  echo "$line" >> "$log" || exit 20
  count=$(( (count+1) % 1500 ))
 done
)
