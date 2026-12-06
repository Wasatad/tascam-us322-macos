#!/bin/bash
set -euo pipefail
cd "$(dirname "$0")"
label=local.tascam.us322.uac2
domain="gui/$(id -u)"
base="$HOME/Library/Application Support/$label"
plist="$HOME/Library/LaunchAgents/$label.plist"
case "${1:-}" in
install)
    [[ -x build/probe && ! -e "$plist" && ! -e "$base" ]] || { echo 'Сначала соберите probe или удалите прежнюю установку.'; exit 1; }
    mkdir -p "$base" "$(dirname "$plist")"
    install -m 755 build/probe "$base/probe"
    /usr/bin/python3 - "$label" "$base/probe" "$plist" <<'PY'
import plistlib,sys
label,tool,plist=sys.argv[1:]
with open(plist,'xb') as f:
    plistlib.dump(dict(Label=label,ProgramArguments=[tool,'--uac2'],RunAtLoad=True,StartInterval=10),f)
PY
    plutil -lint "$plist"
    launchctl bootstrap "$domain" "$plist"
    ;;
uninstall)
    if launchctl print "$domain/$label" >/dev/null 2>&1; then
        launchctl bootout "$domain/$label"
    fi
    rm -f "$plist" "$base/probe"
    if [[ -d "$base" ]]; then rmdir "$base"; fi
    ;;
*) echo "usage: bash agent.sh install|uninstall"; exit 2;;
esac
