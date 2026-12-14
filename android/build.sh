#!/bin/bash
# Build SyncLightBox.apk manual (aapt2 + javac + d8 + zipalign + apksigner)
set -e
cd "$(dirname "$0")"
export JAVA_HOME="${JAVA_HOME:-$HOME/workspace/tools/jdk21}"
export PATH="$JAVA_HOME/bin:$PATH"
SDK="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/workspace/tools/android-sdk}}"
BUILD_TOOLS_VERSION="${BUILD_TOOLS_VERSION:-34.0.0}"
ANDROID_PLATFORM="${ANDROID_PLATFORM:-android-28}"
BT="$SDK/build-tools/$BUILD_TOOLS_VERSION"
AJAR="$SDK/platforms/$ANDROID_PLATFORM/android.jar"
SRC=app/src/main
OUT=build
rm -rf "$OUT" && mkdir -p "$OUT/classes" "$OUT/dex" "$OUT/res"

"$BT/aapt2" compile --dir "$SRC/res" -o "$OUT/res/res.zip"
"$BT/aapt2" link -o "$OUT/unsigned.apk" -I "$AJAR" \
  --manifest "$SRC/AndroidManifest.xml" "$OUT/res/res.zip"

find "$SRC/java" -name '*.java' > "$OUT/sources.txt"
javac -source 8 -target 8 -bootclasspath "$AJAR" -d "$OUT/classes" @"$OUT/sources.txt"
"$BT/d8" --lib "$AJAR" --min-api 26 --output "$OUT/dex" $(find "$OUT/classes" -name '*.class')

cd "$OUT/dex" && zip -q ../unsigned.apk classes.dex && cd ../..
"$BT/zipalign" -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"

if [ ! -f synclight.keystore ]; then
  keytool -genkeypair -keystore synclight.keystore -alias synclight \
    -keyalg RSA -keysize 2048 -validity 10000 \
    -storepass synclight -keypass synclight \
    -dname "CN=SyncLight, O=Sagalana, C=ID"
fi
VERSION_NAME=$(sed -n 's/.*android:versionName="\([^"]*\)".*/\1/p' "$SRC/AndroidManifest.xml")
APK="SyncLightBox-v${VERSION_NAME}.apk"
"$BT/apksigner" sign --ks synclight.keystore --ks-pass pass:synclight \
  --key-pass pass:synclight --out "$APK" "$OUT/aligned.apk"
"$BT/apksigner" verify --verbose "$APK" | head -5
"$BT/aapt2" dump badging "$APK" | head -8
ls -l "$APK"
md5sum "$APK"
