#!/usr/bin/env bash
# Build, sign, package and notarise Garden Hose.
#   GH_NOTARY_PROFILE=YOUR_PROFILE tools/package-macos.sh     everything
#   tools/package-macos.sh --no-notarize                        sign and package only, sends Apple nothing but timestamps
#   ... --skip-build                                            package what is already built in $GH_BUILD_DIR
set -euo pipefail
cd "$(dirname "$0")/.."
SKIP_BUILD=0; NOTARIZE=1
for a in "$@"; do case "$a" in
    --skip-build) SKIP_BUILD=1 ;; --no-notarize) NOTARIZE=0 ;; *) echo "unknown flag: $a" >&2; exit 2 ;;
esac; done
log() { printf '\n[package] %s\n' "$*"; }
die() { printf '\n[package] ERROR: %s\n' "$*" >&2; exit 1; }

VERSION="$(sed -nE 's/^project\(GardenHose VERSION ([0-9.]+).*/\1/p' CMakeLists.txt)"
LABEL="$(sed -nE 's/^set\(GH_VERSION_LABEL "([^"]+)".*/\1/p' CMakeLists.txt)"
[[ -n "$VERSION" && -n "$LABEL" ]] || die "no version in CMakeLists.txt"
BUILD="${GH_BUILD_DIR:-build_release}"
STAGE="$(mktemp -d)"; trap 'rm -rf "$STAGE"' EXIT
identity() { security find-identity -v -p "$1" | sed -nE "s/^ *[0-9]+\) [0-9A-F]+ \"($2[^\"]*)\"$/\1/p" | head -n 1; }
APP_ID="${GH_APP_IDENTITY:-$(identity codesigning 'Developer ID Application')}"
INST_ID="${GH_INSTALLER_IDENTITY:-$(identity basic 'Developer ID Installer')}"
[[ -n "$APP_ID" && -n "$INST_ID" ]] || die "both Developer ID certificates must be in the keychain"
AUTH=()
if [[ $NOTARIZE -eq 1 ]]; then
    [[ -n "${GH_NOTARY_PROFILE:-}" ]] || die "set GH_NOTARY_PROFILE, or pass --no-notarize"
    AUTH=(--keychain-profile "$GH_NOTARY_PROFILE")
    # `history` exits 0 even when refused, so read what it says
    CHECK="$(xcrun notarytool history "${AUTH[@]}" 2>&1 || true)"
    ! grep -qiE '^error|status code' <<<"$CHECK" || die "notary credentials refused: $CHECK"
fi

if [[ $SKIP_BUILD -eq 0 ]]; then
    log "Build $LABEL (universal, Release)"
    cmake -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DGH_COPY_PLUGIN_AFTER_BUILD=OFF
    cmake --build "$BUILD" --target GardenHose_AU GardenHose_VST3 GardenHose_CLAP
fi

mkdir -p "$STAGE/pkgs" "$STAGE/res" "$STAGE/scripts" dist
cp Resources/pkg-scripts/postinstall "$STAGE/scripts/"; chmod +x "$STAGE/scripts/postinstall"
component() { # kind, bundle, install folder, scripts?
    local kind="$1" src="$BUILD/GardenHose_artefacts/Release/$2" root="$STAGE/root-$1" plist="$STAGE/$1.plist"
    [[ -d "$src" ]] || die "missing $src"
    mkdir -p "$root"; ditto --norsrc --noextattr --noqtn "$src" "$root/$(basename "$src")"
    local bundle="$root/$(basename "$src")"
    log "Sign $(basename "$src")"
    codesign --force --options runtime --timestamp --entitlements Resources/GardenHose.entitlements --sign "$APP_ID" "$bundle"
    codesign --verify --strict "$bundle"
    local archs; archs="$(lipo -archs "$bundle/Contents/MacOS/Garden Hose")"
    [[ "$archs" == *arm64* && "$archs" == *x86_64* ]] || die "$kind is not universal: $archs"
    # Not relocatable, or Installer would "upgrade" a dev copy in ~/Library instead.
    pkgbuild --analyze --root "$root" "$plist" >/dev/null
    plutil -replace 0.BundleIsRelocatable -bool NO "$plist"
    local extra=(); [[ "$kind" == au ]] && extra=(--scripts "$STAGE/scripts")
    pkgbuild --root "$root" --component-plist "$plist" --identifier "com.amfas.gardenhose.$kind" --version "$VERSION" \
        --install-location "$3" ${extra[@]+"${extra[@]}"} "$STAGE/pkgs/GardenHose_$kind.pkg"
}
component au   "AU/Garden Hose.component" /Library/Audio/Plug-Ins/Components
component vst3 "VST3/Garden Hose.vst3"    /Library/Audio/Plug-Ins/VST3
component clap "CLAP/Garden Hose.clap"    /Library/Audio/Plug-Ins/CLAP

OUT="dist/Garden_Hose_${LABEL// /_}.pkg"; [[ $NOTARIZE -eq 1 ]] || OUT="dist/Garden_Hose_${LABEL// /_}-not-notarised.pkg"
cp Resources/pkg/welcome.txt "$STAGE/res/"; sed "s/@VERSION@/$LABEL/g" Resources/pkg/Distribution.xml > "$STAGE/Distribution.xml"
rm -f "$OUT"
productbuild --distribution "$STAGE/Distribution.xml" --resources "$STAGE/res" --package-path "$STAGE/pkgs" --sign "$INST_ID" --timestamp "$OUT"
pkgutil --check-signature "$OUT" | head -n 4
if [[ $NOTARIZE -eq 1 ]]; then
    log "Notarise (usually a few minutes)"
    xcrun notarytool submit "$OUT" "${AUTH[@]}" --wait --timeout 1h --output-format json > "$STAGE/r.json" || true
    [[ "$(plutil -extract status raw -o - "$STAGE/r.json" 2>/dev/null)" == Accepted ]] || { cat "$STAGE/r.json"; xcrun notarytool log "$(plutil -extract id raw -o - "$STAGE/r.json")" "${AUTH[@]}" || true; die "not accepted"; }
    xcrun stapler staple "$OUT"; spctl --assess --type install --verbose=2 "$OUT"
fi
log "Done: $OUT"
