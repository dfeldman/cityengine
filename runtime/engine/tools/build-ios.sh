#!/bin/bash
# The iOS app: bash runtime/engine/tools/build-ios.sh sim|device -> runtime/build/engine-ios-<which>/cityride.app. J=3 jobs.
# sim: xcrun simctl install booted <app>; SIMCTL_CHILD_GP_ARGS='--ride-smoke=60' xcrun simctl launch --console booted org.cityengine.cityride. It reads the repo's data straight from this Mac.
# device: compiled for arm64, unsigned: a phone needs the owner's signing (codesign with a development identity and profile).
set -e; cd "$(dirname "$0")/../../.."; export DEVELOPER_DIR=${DEVELOPER_DIR:-/Applications/Xcode.app/Contents/Developer}
case ${1:-sim} in sim) SDK=iphonesimulator; SLANG=metal_sim; PLAT=iPhoneSimulator;; device) SDK=iphoneos; SLANG=metal_ios; PLAT=iPhoneOS;; *) echo "sim or device"; exit 2;; esac
OUT=runtime/build/engine-ios-${1:-sim}
python3 runtime/engine/tools/bake_shaders.py --slang $SLANG | tail -1
[ $SLANG = metal_ios ] && { python3 runtime/engine/tools/metal_libs.py --slang metal_ios --jobs "${J:-3}" | tail -1; }   # compiled ahead; the simulator compiles the texts itself
[ -f $OUT/CMakeCache.txt ] || cmake -S runtime/engine -B $OUT -DCMAKE_SYSTEM_NAME=iOS -DCMAKE_OSX_SYSROOT=$SDK -DCMAKE_OSX_ARCHITECTURES=arm64 -DCMAKE_OSX_DEPLOYMENT_TARGET=16.0 -DIOS_PLATFORM=$PLAT >/dev/null
cmake --build $OUT -j "${J:-3}"; echo "built $OUT/cityride.app"
