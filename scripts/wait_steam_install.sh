#!/usr/bin/env bash
set -euo pipefail
ACF="/home/magister_fyoda/.local/share/Steam/steamapps/appmanifest_4150720.acf"
DEST="/home/magister_fyoda/.local/share/Steam/steamapps/common/PUKEY_GODDESS_SHOT_TRICK"
echo "Waiting for Steam app 4150720 (PUKEY GODDESS SHOT TRICK) to finish installing..."
while true; do
    flags=$(grep -oP '"StateFlags"\s+"\K[0-9]+' "$ACF" 2>/dev/null || echo "0")
    dl=$(grep -oP '"BytesDownloaded"\s+"\K[0-9]+' "$ACF" 2>/dev/null || echo "0")
    tot=$(grep -oP '"BytesToDownload"\s+"\K[0-9]+' "$ACF" 2>/dev/null || echo "0")
    if [[ "$flags" == "4" ]] && [[ -d "$DEST/PUKEY_GODDESS_SHOT_TRICK/Binaries/Win64" ]]; then
        echo "INSTALL_COMPLETE flags=$flags dl=$dl/$tot dest=$DEST"
        exit 0
    fi
    echo "$(date +%H:%M:%S) flags=$flags downloaded=${dl}/${tot}"
    sleep 15
done
