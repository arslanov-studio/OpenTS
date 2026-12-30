#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
sdk=${ANDROID_HOME:?Set ANDROID_HOME to the Android SDK directory}
tools="$sdk/build-tools/35.0.0"
platform="$sdk/platforms/android-35/android.jar"
out="$PWD/build/kitkat"
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
mkdir -p "$out" "$work"/{classes,assets,dex}
cp build/bin/Game "$work/assets/"
cp -r build/bin/ui "$work/assets/"
cp LICENSE.md THIRD_PARTY_NOTICES.md "$work/assets/"
cp -r thirdparty/licenses "$work/assets/"
javac -encoding UTF-8 -source 8 -target 8 -bootclasspath "$platform" -d "$work/classes" port/android/src/*.java
"$tools/d8" --min-api 19 --lib "$platform" --output "$work/dex" "$work"/classes/studio/arslanov/opents/*.class
"$tools/aapt" package -f -M port/android/AndroidManifest.xml -I "$platform" -A "$work/assets" -F "$work/raw.apk"
(cd "$work/dex" && "$tools/aapt" add "$work/raw.apk" classes.dex)
"$tools/zipalign" -f 4 "$work/raw.apk" "$work/aligned.apk"
keytool -genkeypair -alias test -keystore "$work/test.jks" -storepass android -keypass android \
    -dname "CN=OpenTS ARMv7 test" -keyalg RSA -keysize 2048 -validity 3650
apk="$out/OpenTS-Android44-armv7-test.apk"
"$tools/apksigner" sign --ks "$work/test.jks" --ks-pass pass:android --key-pass pass:android \
    --v1-signing-enabled true --out "$apk" "$work/aligned.apk"
"$tools/apksigner" verify --verbose --min-sdk-version 19 "$apk"
"$tools/aapt" dump badging "$apk" > "$work/info"
grep -Fx "sdkVersion:'19'" "$work/info"
unzip -tq "$apk"
(cd "$out" && sha256sum OpenTS-Android44-armv7-test.apk > SHA256SUMS.txt)
