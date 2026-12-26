#!/bin/zsh
if [[ "$1" == "ci" ]]; then
	export IS_CI=1
else
	export IS_CI=0
fi
set -e
brew install autoconf automake libtool upx cmake ninja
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
	# Only libnvgt.dylib, in a build directory of its own because its options change how everything else is compiled.
	cmake --preset macos -B build/library -DNVGT_LIBRARY=ON -DNVGT_STUBS=OFF -DNVGT_PLUGINS=OFF
	cmake --build build/library --target nvgt_library_publish
	echo NVGT library built.
	exit
fi
cmake --preset macos
cmake --build --preset macos
echo Building NVGT IOS stubs...
cmake --preset ios
cmake --build --preset ios
echo NVGT built.
