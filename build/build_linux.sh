#!/bin/bash
if [[ "$1" == "ci" ]]; then
	export IS_CI=1
else
	export IS_CI=0
fi
cross_compiler="gcc-aarch64-linux-gnu g++-aarch64-linux-gnu"
if [[ "$(uname -m)" == "aarch64" ]]; then
	cross_compiler="" # The native compiler already targets ARM64.
fi
sudo apt update -y
sudo apt install -y build-essential cmake ninja-build libtool libsystemd-dev libasound2-dev libx11-dev libgtk-4-dev libglib2.0-dev libspeechd-dev libudev-dev linux-libc-dev libxrandr-dev pkg-config zip $cross_compiler
set -e
echo Building NVGT...
if [[ "$IS_CI" != 1 ]]; then
	# Assumed to not be running on CI; NVGT should be cloned outside of deps first.
	echo Not running on CI.
	git clone --depth 1 https://github.com/samtupy/nvgt||true
	cd nvgt
else
	echo Running on CI.
fi
if [[ "$2" == "library" ]]; then
	# Only libnvgt.so, in a build directory of its own because its options change how everything else is compiled.
	cmake --preset linux -B build/library -DNVGT_LIBRARY=ON -DNVGT_STUBS=OFF -DNVGT_PLUGINS=OFF
	cmake --build build/library --target nvgt_library_publish
	echo NVGT library built.
	exit
fi
cmake --preset linux
cmake --build --preset linux
echo NVGT built.
