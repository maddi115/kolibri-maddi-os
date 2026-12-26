#!/bin/bash
# Saves your AI key on the KOLIBRI stick, for the chat. It never goes on GitHub, and it isn't shown while you paste.
USB="${1:-/run/media/$USER/KOLIBRI}"; F="$USB/keys.txt"
[ -f "$USB/kolibri.raw" ] || { echo "STOP: can't find the KOLIBRI stick. Plug it in and open it first."; exit 1; }
echo "Which AI is the key for?  1 MiniMax   2 Claude"; read -rp "Type 1 or 2, then Enter: " n
case "$n" in 1) name=minimax;; 2) name=claude;; *) echo "STOP: type 1 or 2."; exit 1;; esac
read -rsp "Paste the $name key, then Enter (it stays hidden): " key; echo; key="$(printf %s "$key" | tr -d '[:space:]')"
[ ${#key} -ge 8 ] || { echo "STOP: that looks too short to be a key. Nothing was changed."; exit 1; }
new="$( { grep -v "^$name=" "$F" 2>/dev/null; echo "$name=$key"; } )"
printf '%s\n' "$new" > "$F" && sync && echo "SAVED: the $name key is on your stick. If maddis-os is open, open the chat again."
