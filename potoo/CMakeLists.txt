# Only the engine's own calls are visible. Anything else the loader could share between two copies
# of this library in one process would keep state from the last game.
add_library(potoo-ppsspp SHARED potoo_engine.cpp potoo_engine.h read.cpp lan.cpp lan.h lan_engine.h sockets.cpp)
target_include_directories(potoo-ppsspp PRIVATE ${CMAKE_SOURCE_DIR})
target_link_libraries(potoo-ppsspp PRIVATE Core ${CMAKE_THREAD_LIBS_INIT})
if(APPLE)
	target_link_options(potoo-ppsspp PRIVATE "LINKER:-exported_symbols_list,${CMAKE_CURRENT_SOURCE_DIR}/exports.txt")
	set_target_properties(potoo-ppsspp PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exports.txt)
	target_link_libraries(potoo-ppsspp PRIVATE "-framework Foundation -framework CoreGraphics -framework QuartzCore -framework Metal -framework IOSurface")
else()
	target_link_options(potoo-ppsspp PRIVATE "LINKER:--version-script=${CMAKE_CURRENT_SOURCE_DIR}/exports.map" LINKER:--no-undefined)
	set_target_properties(potoo-ppsspp PROPERTIES LINK_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/exports.map)
	target_link_libraries(potoo-ppsspp PRIVATE -Wl,--no-as-needed GL)
	# PPSSPP's own test program on lan.cpp, for the ad hoc pair tests (lan_pairs.py).
	add_executable(potoo-lan-headless ../headless/Headless.cpp ../headless/Compare.cpp ../headless/ReverseEngineer.cpp lan.cpp lan_standin.cpp)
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
