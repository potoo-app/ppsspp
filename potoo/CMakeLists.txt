# Only the engine's own calls are visible. Anything else the loader could share between two copies
# of this library in one process would keep state from the last game.
add_library(potoo-ppsspp SHARED potoo_engine.cpp potoo_engine.h follow.cpp follow.h read.cpp lan.cpp lan.h lan_engine.h sockets.cpp)
target_include_directories(potoo-ppsspp PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(potoo-ppsspp PRIVATE Core ${CMAKE_THREAD_LIBS_INIT})
if(APPLE)
	target_link_options(potoo-ppsspp PRIVATE "LINKER:-exported_symbols_list,${CMAKE_CURRENT_SOURCE_DIR}/exports.txt")
	set_target_properties(potoo-ppsspp PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exports.txt)
	target_sources(potoo-ppsspp PRIVATE darwin.cpp ../Common/Render/Text/draw_text_cocoa.mm)
	set_source_files_properties(../Common/Render/Text/draw_text_cocoa.mm PROPERTIES COMPILE_FLAGS -fobjc-arc)
	target_link_libraries(potoo-ppsspp PRIVATE "-framework Foundation -framework CoreGraphics -framework CoreText -framework QuartzCore -framework Metal -framework IOSurface")
	if(IOS)
		target_link_libraries(potoo-ppsspp PRIVATE "-framework UIKit")
	else()
		target_link_libraries(potoo-ppsspp PRIVATE "-framework AppKit")
		# The app Potoo starts for a game on a Mac.
		add_executable(potoo-mac MACOSX_BUNDLE mac/main.mm lan_socket.cpp)
		foreach(language en de es fr ja zh-Hans zh-Hant)
			target_sources(potoo-mac PRIVATE mac/${language}.lproj/Localizable.strings)
			set_source_files_properties(mac/${language}.lproj/Localizable.strings PROPERTIES MACOSX_PACKAGE_LOCATION Resources/${language}.lproj)
		endforeach()
		target_include_directories(potoo-mac PRIVATE ${CMAKE_SOURCE_DIR})
		target_link_libraries(potoo-mac PRIVATE potoo-ppsspp "-framework AppKit -framework AudioToolbox -framework Carbon -framework GameController -framework QuartzCore")
		target_compile_options(potoo-mac PRIVATE -fobjc-arc -mmacosx-version-min=26.0)
		target_link_options(potoo-mac PRIVATE -mmacosx-version-min=26.0)
		set_target_properties(potoo-mac PROPERTIES
			OUTPUT_NAME PPSSPP
			MACOSX_BUNDLE_INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/mac/Info.plist
			BUILD_WITH_INSTALL_RPATH ON
			INSTALL_RPATH @executable_path/../Frameworks)
		add_custom_command(TARGET potoo-mac POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_BUNDLE_CONTENT_DIR:potoo-mac>/Frameworks
			COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:potoo-ppsspp> $<TARGET_BUNDLE_CONTENT_DIR:potoo-mac>/Frameworks/)
	endif()
else()
	target_link_options(potoo-ppsspp PRIVATE "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/exports.map" LINKER:--no-undefined)
	set_target_properties(potoo-ppsspp PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exports.map)
	target_link_libraries(potoo-ppsspp PRIVATE -Wl,--no-as-needed GL)
	# PPSSPP's own test program on lan.cpp, for the ad hoc pair tests (lan_pairs.py).
	add_executable(potoo-lan-headless ../headless/Headless.cpp ../headless/Compare.cpp ../headless/ReverseEngineer.cpp lan.cpp lan_socket.cpp lan_standin.cpp)
	target_include_directories(potoo-lan-headless PRIVATE ${CMAKE_SOURCE_DIR})
	target_link_libraries(potoo-lan-headless PRIVATE Core ${CMAKE_THREAD_LIBS_INIT} GL)
endif()

add_executable(potoo-rounds rounds.cpp)
target_link_libraries(potoo-rounds PRIVATE ${CMAKE_DL_LIBS} ${CMAKE_THREAD_LIBS_INIT})
set_target_properties(potoo-rounds PROPERTIES MACOSX_BUNDLE OFF)

# What a build host asks about the files it finds.
add_executable(potoo-reader reader.cpp)
target_link_libraries(potoo-reader PRIVATE potoo-ppsspp)
set_target_properties(potoo-reader PROPERTIES MACOSX_BUNDLE OFF)
