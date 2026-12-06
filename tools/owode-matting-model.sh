#!/usr/bin/env bash
# SPDX-License-Identifier: GPL-3.0-or-later
set -euo pipefail

model_dir="${OWODE_MATTING_MODEL_DIR:-${XDG_DATA_HOME:-$HOME/.local/share}/owode/models}"
system_dir="${OWODE_MATTING_SYSTEM_MODEL_DIR:-/usr/share/owode/models}"

catalog() {
    cat <<'EOF'
silueta|silueta.onnx|44|320|imagenet|Apache-2.0|https://github.com/danielgatis/rembg/releases/download/v0.0.0/silueta.onnx|Balanced general/portrait/anime matting (default)
u2netp|u2netp.onnx|5|320|imagenet|Apache-2.0|https://github.com/danielgatis/rembg/releases/download/v0.0.0/u2netp.onnx|Ultra-lightweight fast salient object detection
isnet-general-use|isnet-general-use.onnx|176|1024|half|Apache-2.0|https://github.com/danielgatis/rembg/releases/download/v0.0.0/isnet-general-use.onnx|High-resolution general & illustration segmentation
rmbg-1.4-q|rmbg-1.4-quantized.onnx|44|1024|half|bria-rmbg-1.4|https://huggingface.co/briaai/RMBG-1.4/resolve/main/onnx/model_quantized.onnx|Quantized RMBG-1.4 (fine hair/edge matting; non-commercial license)
EOF
}

find_model() {
    local filename="$1"
    if [[ -s "$model_dir/$filename" ]]; then
        printf '%s\n' "$model_dir/$filename"
        return 0
    fi
    if [[ -s "$system_dir/$filename" ]]; then
        printf '%s\n' "$system_dir/$filename"
        return 0
    fi
    return 1
}

lookup_entry() {
    local target="$1"
    local line
    while IFS= read -r line; do
        [[ -z "$line" ]] && continue
        if [[ "${line%%|*}" == "$target" ]]; then
            printf '%s\n' "$line"
            return 0
        fi
    done < <(catalog)
    return 1
}

cmd="${1:-status}"
case "$cmd" in
    list|status)
        printf 'Model directory: %s\n' "$model_dir"
        while IFS='|' read -r id filename size_mb input_size norm license url desc; do
            [[ -z "$id" ]] && continue
            if resolved="$(find_model "$filename")"; then
                state="installed ($resolved)"
            else
                state="not-installed"
            fi
            printf '%-20s %-6s MB  %-4spx  %-13s  [%s]  %s\n' \
                "$id" "$size_mb" "$input_size" "$license" "$state" "$desc"
        done < <(catalog)
        ;;
    path)
        id="${2:-silueta}"
        entry="$(lookup_entry "$id")" || { echo "Unknown model: $id" >&2; exit 2; }
        IFS='|' read -r _ filename _ <<<"$entry"
        find_model "$filename"
        ;;
    download)
        id="${2:-silueta}"
        entry="$(lookup_entry "$id")" || { echo "Unknown model: $id" >&2; exit 2; }
        IFS='|' read -r _ filename size_mb _ _ _ url desc <<<"$entry"
        mkdir -p "$model_dir"
        dest="$model_dir/$filename"
        tmp="$dest.tmp.$$"
        trap 'rm -f "$tmp"' EXIT
        echo "Downloading $id (~${size_mb} MB: $desc) -> $dest"
        curl -fL --retry 2 --progress-bar "$url" -o "$tmp"
        [[ -s "$tmp" ]] || { echo "Downloaded file is empty: $tmp" >&2; exit 1; }
        mv -f "$tmp" "$dest"
        chmod 0644 "$dest"
        echo "Installed: $dest"
        ;;
    remove)
        id="${2:?Usage: $0 remove <model-id>}"
        entry="$(lookup_entry "$id")" || { echo "Unknown model: $id" >&2; exit 2; }
        IFS='|' read -r _ filename _ <<<"$entry"
        rm -f "$model_dir/$filename"
        echo "Removed: $model_dir/$filename"
        ;;
    *)
        echo "Usage: $0 {status|list|path [id]|download [id]|remove <id>}" >&2
        exit 2
        ;;
esac
