#!/bin/sh
# Watch the sandboxes of running agents: print a line when one shows no file
# activity (source, objects, test log, frames) for STALL minutes, and again
# when it moves on. For the main session's Monitor.
#
#   sh scripts/agent-watch.sh [STALL_MINUTES] NAME...
repo=$(cd "$(dirname "$0")/.." && pwd)
stall=12
case "$1" in [0-9]*) stall=$1; shift ;; esac
for name in "$@"; do eval "stalled_$name=0"; done
while :; do
	now=$(date +%s)
	for name in "$@"; do
		box="$repo/agents/$name"
		[ -d "$box" ] || continue
		newest=$(find "$box/src" "$box/include" "$box/scripts" "$box/build/obj" "$box/build/dolphin-user/Logs" \
			"$box/build/dolphin-user/Dump" "$box/build/main.dol" -maxdepth 1 -printf '%T@\n' 2>/dev/null | sort -n | tail -1)
		idle=$(( (now - ${newest%.*}) / 60 ))
		eval "was=\$stalled_$name"
		if [ "$idle" -ge "$stall" ] && [ "$was" = 0 ]; then
			echo "STALLED? $name: no file activity for $idle minutes"
			eval "stalled_$name=1"
		elif [ "$idle" -lt "$stall" ] && [ "$was" = 1 ]; then
			echo "moving again: $name"
			eval "stalled_$name=0"
		fi
	done
	sleep 60
done
