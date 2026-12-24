# Source from the app directory before launching the CES demo on Raspberry Pi.
export SDL_FRAMEBUFFER_ACCELERATION=0 TUYA_SDL_USE_SURFACE=0

# The board driver opens ALSA "default" for both directions. Prefer USB when
# present and allow the app's persisted CES_ALSA_* values to override these picks.
ces_pick_pcm() {
    first=
    for path in /proc/asound/card[0-9]*/pcm0"$1"; do
        [ -d "$path" ] || continue
        card=${path%/*}
        number=${card##*card}
        [ -n "$first" ] || first="plughw:$number,0"
        if [ -e "$card/stream0" ] || [ -e "$card/usbid" ]; then
            echo "plughw:$number,0"
            return
        fi
    done
    echo "$first"
}

if [ -z "${ALSA_CONFIG_PATH:-}" ] && [ -r "$PWD/ces-alsa.conf" ] && [ -r /usr/share/alsa/alsa.conf ]; then
    CES_DEFAULT_CAPTURE=$(ces_pick_pcm c)
    CES_DEFAULT_PLAYBACK=$(ces_pick_pcm p)
    if [ -n "$CES_DEFAULT_CAPTURE" ] && [ -n "$CES_DEFAULT_PLAYBACK" ]; then
        export CES_DEFAULT_CAPTURE CES_DEFAULT_PLAYBACK
        export ALSA_CONFIG_PATH="$PWD/ces-alsa.conf"
    fi
fi
