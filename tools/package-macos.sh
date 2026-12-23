#!/usr/bin/env bash
# Build, sign, package and notarise Again and Again. Same pipeline as Grid Theory.
#   AA_NOTARY_PROFILE=LOOPSAB_NOTARY tools/package-macos.sh     everything
#   tools/package-macos.sh --no-notarize                        sign and package only, sends Apple nothing but timestamps
#   ... --skip-build                                            package what is already built in $AA_BUILD_DIR
# CI passes AA_NOTARY_KEY_PATH/KEY_ID/ISSUER (App Store Connect key) or AA_NOTARY_APPLE_ID/PASSWORD/TEAM_ID instead
# of a profile. AA_VERSION names the output, e.g. 0.1.0-beta.1.
# A notary profile belongs to the team, not the app, so Loop Saboteur's works here.
set -euo pipefail
cd "$(dirname "$0")/.."
SKIP_BUILD=0; NOTARIZE=1
for a in "$@"; do case "$a" in
    --skip-build) SKIP_BUILD=1 ;; --no-notarize) NOTARIZE=0 ;; *) echo "unknown flag: $a" >&2; exit 2 ;;
esac; done
log() { printf '\n[package] %s\n' "$*"; }
die() { printf '\n[package] ERROR: %s\n' "$*" >&2; exit 1; }

VERSION="$(sed -nE 's/^project\(AgainAndAgain VERSION ([0-9.]+).*/\1/p' CMakeLists.txt)"
[[ -n "$VERSION" ]] || die "no version in CMakeLists.txt"
NAME="${AA_VERSION:-$VERSION}"
[[ "${NAME%%-*}" == "$VERSION" ]] || die "AA_VERSION $NAME does not match $VERSION in CMakeLists.txt"
BUILD="${AA_BUILD_DIR:-build_release}"
STAGE="$(mktemp -d)"; trap 'rm -rf "$STAGE"' EXIT
identity() { security find-identity -v -p "$1" | sed -nE "s/^ *[0-9]+\) [0-9A-F]+ \"($2[^\"]*)\"$/\1/p" | head -n 1; }
APP_ID="${AA_APP_IDENTITY:-$(identity codesigning 'Developer ID Application')}"
INST_ID="${AA_INSTALLER_IDENTITY:-$(identity basic 'Developer ID Installer')}"
[[ -n "$APP_ID" && -n "$INST_ID" ]] || die "both Developer ID certificates must be in the keychain"
AUTH=()
if [[ $NOTARIZE -eq 1 ]]; then
    if [[ -n "${AA_NOTARY_PROFILE:-}" ]]; then AUTH=(--keychain-profile "$AA_NOTARY_PROFILE")
    elif [[ -n "${AA_NOTARY_KEY_PATH:-}" ]]; then AUTH=(--key "$AA_NOTARY_KEY_PATH" --key-id "$AA_NOTARY_KEY_ID" --issuer "$AA_NOTARY_ISSUER")
    elif [[ -n "${AA_NOTARY_APPLE_ID:-}" ]]; then AUTH=(--apple-id "$AA_NOTARY_APPLE_ID" --password "$AA_NOTARY_PASSWORD" --team-id "$AA_NOTARY_TEAM_ID")
    else die "set AA_NOTARY_PROFILE, or pass --no-notarize"; fi
    # `history` exits 0 even when refused, so read what it says
    CHECK="$(xcrun notarytool history "${AUTH[@]}" 2>&1 || true)"
    ! grep -qiE '^error|status code' <<<"$CHECK" || die "notary credentials refused: $CHECK"
fi

if [[ $SKIP_BUILD -eq 0 ]]; then
    log "Build $NAME (universal, Release)"
    cmake -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" -DAA_COPY_PLUGIN_AFTER_BUILD=OFF
    cmake --build "$BUILD" --target AgainAndAgain_AU AgainAndAgain_VST3 AgainAndAgain_CLAP
fi

mkdir -p "$STAGE/pkgs" "$STAGE/res" "$STAGE/scripts" dist
cp Resources/pkg-scripts/postinstall "$STAGE/scripts/"; chmod +x "$STAGE/scripts/postinstall"
component() { # kind, bundle, install folder, scripts?
    local kind="$1" src="$BUILD/AgainAndAgain_artefacts/Release/$2" root="$STAGE/root-$1" plist="$STAGE/$1.plist"
    [[ -d "$src" ]] || die "missing $src"
    mkdir -p "$root"; ditto --norsrc --noextattr --noqtn "$src" "$root/$(basename "$src")"
    local bundle="$root/$(basename "$src")"
    log "Sign $(basename "$src")"
    codesign --force --options runtime --timestamp --entitlements Resources/AgainAndAgain.entitlements --sign "$APP_ID" "$bundle"
    codesign --verify --strict "$bundle"
    local archs; archs="$(lipo -archs "$bundle/Contents/MacOS/Again and Again")"
    [[ "$archs" == *arm64* && "$archs" == *x86_64* ]] || die "$kind is not universal: $archs"
    # Not relocatable, or Installer would "upgrade" a dev copy in ~/Library instead.
    pkgbuild --analyze --root "$root" "$plist" >/dev/null
    plutil -replace 0.BundleIsRelocatable -bool NO "$plist"
    local extra=(); [[ "$kind" == au ]] && extra=(--scripts "$STAGE/scripts")
    pkgbuild --root "$root" --component-plist "$plist" --identifier "com.amfas.againandagain.$kind" --version "$VERSION" \
        --install-location "$3" ${extra[@]+"${extra[@]}"} "$STAGE/pkgs/AgainAndAgain_$kind.pkg"
}
component au   "AU/Again and Again.component" /Library/Audio/Plug-Ins/Components
component vst3 "VST3/Again and Again.vst3"    /Library/Audio/Plug-Ins/VST3
component clap "CLAP/Again and Again.clap"    /Library/Audio/Plug-Ins/CLAP

OUT="dist/Again_and_Again_$NAME.pkg"; [[ $NOTARIZE -eq 1 ]] || OUT="dist/Again_and_Again_$NAME-not-notarised.pkg"
cp Resources/pkg/welcome.txt "$STAGE/res/"; sed "s/@VERSION@/$VERSION/g" Resources/pkg/Distribution.xml > "$STAGE/Distribution.xml"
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
