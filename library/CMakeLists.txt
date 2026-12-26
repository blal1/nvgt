# NVGT as a shared library for programs in other languages: nvgt.dll, libnvgt.so or libnvgt.dylib. Built if NVGT_LIBRARY is on.
if(NOT NVGT_TARGET MATCHES "^(windows|macos|linux)$")
	message(FATAL_ERROR "NVGT_LIBRARY is only supported on Windows, macOS and Linux.")
endif()

# The engine is compiled again, so that nvgt itself doesn't change.
set(library_sources ${nvgt_sources})
list(TRANSFORM library_sources PREPEND "${CMAKE_SOURCE_DIR}/" REGEX "^src/")
add_library(nvgt_library SHARED nvgt_library.cpp ${library_sources})
target_include_directories(nvgt_library PRIVATE "${CMAKE_SOURCE_DIR}/src")
target_compile_definitions(nvgt_library PRIVATE NVGT_LIBRARY NO_OBFUSCATE)
nvgt_link_engine(nvgt_library)
set_target_properties(nvgt_library PROPERTIES
	OUTPUT_NAME nvgt
	PDB_NAME nvgt_library # nvgt.pdb belongs to nvgt.exe.
	RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
	LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
	ARCHIVE_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin/library")
if(NVGT_TARGET STREQUAL "linux")
	target_link_options(nvgt_library PRIVATE "-Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/linux_exports.txt" "-Wl,-z,nodelete" "-Wl,-Bsymbolic" "-Wl,-z,defs") # Without defs, a missing function would only be noticed when the library is loaded.
	set_property(TARGET nvgt_library APPEND PROPERTY LINK_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/linux_exports.txt")
elseif(NVGT_TARGET STREQUAL "macos")
	set_target_properties(nvgt_library PROPERTIES MACOSX_RPATH ON)
endif()
nvgt_publish(nvgt_library "${NVGT_RELEASE_DIR}")
