set(libraries)
if(NVGT_TARGET STREQUAL "windows")
	set(libraries runtimeobject ole32 oleaut32 shell32 uuid)
endif()
nvgt_add_plugin(notifications
	SOURCES notifications.cpp
	LIBRARIES ${libraries}
)
