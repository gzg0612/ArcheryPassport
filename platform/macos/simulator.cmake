include(FetchContent)
if(POLICY CMP0135)
  cmake_policy(SET CMP0135 NEW)
endif()
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL2_SOURCE_ARCHIVE "https://www.libsdl.org/release/SDL2-2.32.10.tar.gz"
    CACHE STRING "Official SDL2 source URL or absolute path to the release archive")
FetchContent_Declare(sdl2 URL "${SDL2_SOURCE_ARCHIVE}"
  URL_HASH SHA256=5f5993c530f084535c65a6879e9b26ad441169b3e25d789d83287040a9ca5165)
FetchContent_MakeAvailable(sdl2)

set(licenses LICENSE third_party/LVGL.txt third_party/SDL.txt ui/fonts/OFL.txt)
add_executable(passport_ui MACOSX_BUNDLE platform/macos/main.cpp ${licenses})
set_target_properties(passport_ui PROPERTIES
  OUTPUT_NAME ArcheryPassport
  RESOURCE "${licenses}"
  MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/Info.plist.in")
target_link_libraries(passport_ui PRIVATE SDL2::SDL2-static)
add_custom_command(TARGET passport_ui POST_BUILD
  COMMAND /usr/bin/codesign --force --sign - "$<TARGET_BUNDLE_DIR:passport_ui>"
  VERBATIM)
