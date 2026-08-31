cmake_minimum_required(VERSION 3.16)
project(xros-shell CXX)

# C++20 is mandatory: bx/platform.h static_asserts on it, and bgfx.cmake already
# compiles bx/bgfx/bimg as C++20 — so linking our target as C++17 was a mismatch.
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ─── Build type ──────────────────────────────────────────────────────────────
if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

message(STATUS "XROS Shell — Build type: ${CMAKE_BUILD_TYPE}")

# ─── Find host/target packages ───────────────────────────────────────────────
find_package(PkgConfig QUIET)

find_package(SDL2 QUIET)
if(NOT SDL2_FOUND AND PKG_CONFIG_FOUND)
    pkg_check_modules(SDL2 QUIET sdl2)
endif()

find_package(OpenXR QUIET)
if(NOT OpenXR_FOUND AND PKG_CONFIG_FOUND)
    pkg_check_modules(OpenXR QUIET openxr)
endif()

find_package(Freetype QUIET)
if(NOT Freetype_FOUND AND PKG_CONFIG_FOUND)
    pkg_check_modules(Freetype QUIET freetype2)
endif()

find_package(glm QUIET)
if(NOT glm_FOUND AND PKG_CONFIG_FOUND)
    pkg_check_modules(glm QUIET glm)
endif()

# ─── bgfx (via bgfx.cmake) ───────────────────────────────────────────────────
set(BGFX_BUILD_TOOLS       ON  CACHE BOOL "" FORCE)
set(BGFX_BUILD_EXAMPLES    OFF CACHE BOOL "" FORCE)
set(BGFX_INSTALL           OFF CACHE BOOL "" FORCE)
set(BGFX_CUSTOM_TARGETS    OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/bgfx.cmake)

# ─── RmlUi ───────────────────────────────────────────────────────────────────
set(RMLUI_BACKEND_PROVIDER  Off CACHE STRING "" FORCE)
set(RMLUI_SAMPLES_BACKEND   None CACHE STRING "" FORCE)
set(BUILD_SAMPLES           OFF CACHE BOOL "" FORCE)
add_subdirectory(third_party/RmlUi)

# Set RPATH so xros-shell finds RmlUi shared libraries in the same directory
set(CMAKE_INSTALL_RPATH "$ORIGIN")
set(CMAKE_BUILD_WITH_INSTALL_RPATH TRUE)

# ─── Shader compilation ──────────────────────────────────────────────────────
# Shaders are compiled by bgfx's shaderc tool into C headers at build time
set(SHADER_INCLUDE_DIR "${CMAKE_BINARY_DIR}/generated/shaders")
file(MAKE_DIRECTORY "${SHADER_INCLUDE_DIR}")

# Macro: compile a single bgfx shader
macro(xros_compile_shader TYPE SHADER_FILE)
    get_filename_component(SHADER_NAME "${SHADER_FILE}" NAME_WE)
    set(SPIRV_OUT  "${SHADER_INCLUDE_DIR}/${SHADER_NAME}.spirv.h")
    set(GLSL_OUT   "${SHADER_INCLUDE_DIR}/${SHADER_NAME}.glsl.h")

    add_custom_command(
        OUTPUT "${SPIRV_OUT}"
        COMMAND $<TARGET_FILE:shaderc>
            -f "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}"
            -o "${SPIRV_OUT}"
            --type "${TYPE}"
            --platform linux
            --profile spirv
            -i "${CMAKE_CURRENT_SOURCE_DIR}/third_party/bgfx.cmake/bgfx/src"
            --bin2c "${SHADER_NAME}_spirv"
            --varyingdef "${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}" shaderc
        COMMENT "Compiling shader ${SHADER_NAME} (SPIR-V)"
    )
    add_custom_command(
        OUTPUT "${GLSL_OUT}"
        COMMAND $<TARGET_FILE:shaderc>
            -f "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}"
            -o "${GLSL_OUT}"
            --type "${TYPE}"
            --platform linux
            --profile 440
            -i "${CMAKE_CURRENT_SOURCE_DIR}/third_party/bgfx.cmake/bgfx/src"
            --bin2c "${SHADER_NAME}_glsl"
            --varyingdef "${CMAKE_CURRENT_SOURCE_DIR}/shaders/varying.def.sc"
        DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/${SHADER_FILE}" shaderc
        COMMENT "Compiling shader ${SHADER_NAME} (GLSL)"
    )
    list(APPEND COMPILED_SHADERS "${SPIRV_OUT}" "${GLSL_OUT}")
endmacro()

xros_compile_shader(vertex  shaders/vs_basic.sc)
xros_compile_shader(fragment shaders/fs_basic.sc)
xros_compile_shader(vertex  shaders/vs_ui.sc)
xros_compile_shader(fragment shaders/fs_ui.sc)
xros_compile_shader(vertex  shaders/vs_cam.sc)
xros_compile_shader(fragment shaders/fs_cam.sc)

add_custom_target(xros_shaders DEPENDS ${COMPILED_SHADERS})

# ─── HAL Library ─────────────────────────────────────────────────────────────
file(GLOB_RECURSE HAL_SOURCES
    "hal/src/*.cpp"
    "hal/src/backend/mock/*.cpp"
    "hal/src/backend/linux/*.cpp"
)
add_library(xros-hal STATIC ${HAL_SOURCES})
target_include_directories(xros-hal PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/hal/include")
# The linux backend uses SDL2 for input and time
if(TARGET SDL2::SDL2)
    target_link_libraries(xros-hal PRIVATE SDL2::SDL2)
else()
    target_link_libraries(xros-hal PRIVATE ${SDL2_LIBRARIES})
    target_include_directories(xros-hal PRIVATE ${SDL2_INCLUDE_DIRS})
endif()

# ─── HAL Unit Tests ──────────────────────────────────────────────────────────
add_executable(xros-hal-tests hal/tests/hal_tests.cpp)
target_link_libraries(xros-hal-tests PRIVATE xros-hal)

# ─── System Services Library ─────────────────────────────────────────────────
file(GLOB_RECURSE SERVICES_SOURCES "services/src/*.cpp")
add_library(xros-services STATIC ${SERVICES_SOURCES})
target_include_directories(xros-services PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/services/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal/include"
)
target_link_libraries(xros-services PRIVATE xros-hal)

# ─── Services Unit Tests ─────────────────────────────────────────────────────
add_executable(xros-services-tests services/tests/services_tests.cpp)
target_link_libraries(xros-services-tests PRIVATE xros-services xros-hal)

# ─── Application Runtime Library ─────────────────────────────────────────────
file(GLOB_RECURSE RUNTIME_SOURCES "runtime/src/*.cpp")
add_library(xros-runtime STATIC ${RUNTIME_SOURCES})
target_include_directories(xros-runtime PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/runtime/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/sdk/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/services/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal/include"
)
target_link_libraries(xros-runtime PRIVATE xros-services xros-hal)

# ─── Runtime & SDK Unit Tests ────────────────────────────────────────────────
add_executable(xros-runtime-tests runtime/tests/runtime_tests.cpp)
target_include_directories(xros-runtime-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/apps"
)
target_link_libraries(xros-runtime-tests PRIVATE xros-runtime xros-services xros-hal)

# ─── UNI AI Platform Library ─────────────────────────────────────────────────
file(GLOB_RECURSE AI_SOURCES "ai/src/*.cpp")
add_library(xros-ai STATIC ${AI_SOURCES})
target_include_directories(xros-ai PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/ai/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/runtime/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/sdk/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/services/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal/include"
)
target_link_libraries(xros-ai PRIVATE xros-runtime xros-services xros-hal pthread)

# ─── UNI AI Unit Tests ───────────────────────────────────────────────────────
add_executable(xros-ai-tests ai/tests/ai_tests.cpp)
target_include_directories(xros-ai-tests PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/apps"
)
target_link_libraries(xros-ai-tests PRIVATE xros-ai xros-runtime xros-services xros-hal)


# ─── Source files ────────────────────────────────────────────────────────────
set(XROS_SOURCES
    src/main.cpp
    src/xros_shell.cpp
    src/render/render_manager.cpp
    src/render/camera_background.cpp
    src/xr/xr_session.cpp
    src/scene/scene_manager.cpp
    src/scene/grid_floor.cpp
    src/scene/spatial_panel.cpp
    src/ui/ui_manager.cpp
    src/ui/oobe_manager.cpp
    src/ui/rmlui_render_interface.cpp
    src/ui/rmlui_system_interface.cpp
    src/input/input_manager.cpp
)

# ─── Executable ──────────────────────────────────────────────────────────────
add_executable(xros-shell ${XROS_SOURCES})
add_dependencies(xros-shell xros_shaders)

target_include_directories(xros-shell PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/ai/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/runtime/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/sdk/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/services/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/hal/include"
    "${CMAKE_CURRENT_SOURCE_DIR}/apps"
    "${CMAKE_BINARY_DIR}/generated"
    "${CMAKE_BINARY_DIR}/generated/shaders"
    "${FREETYPE_INCLUDE_DIRS}"
)

# SDL2: handle both config-style and legacy module-style
if(TARGET SDL2::SDL2)
    set(SDL2_TARGET SDL2::SDL2)
else()
    set(SDL2_TARGET ${SDL2_LIBRARIES})
    target_include_directories(xros-shell PRIVATE ${SDL2_INCLUDE_DIRS})
endif()

# OpenXR: handle both imported target and PkgConfig/direct library
if(TARGET OpenXR::openxr_loader)
    set(OPENXR_TARGET OpenXR::openxr_loader)
elseif(OpenXR_FOUND AND OpenXR_LIBRARIES)
    set(OPENXR_TARGET ${OpenXR_LIBRARIES})
else()
    set(OPENXR_TARGET "")
endif()

# glm: handle both imported target and PkgConfig
if(TARGET glm::glm)
    set(GLM_TARGET glm::glm)
else()
    set(GLM_TARGET ${glm_LIBRARIES})
    target_include_directories(xros-shell PRIVATE ${glm_INCLUDE_DIRS})
endif()

target_link_libraries(xros-shell
    xros-ai
    xros-runtime
    xros-services
    xros-hal
    bgfx
    bx
    bimg
    RmlCore
    ${OPENXR_TARGET}
    ${SDL2_TARGET}
    ${FREETYPE_LIBRARIES}
    ${GLM_TARGET}
    pthread
    dl
)

# ─── Compile flags ───────────────────────────────────────────────────────────
target_compile_options(xros-shell PRIVATE
    -Wall -Wextra -Wno-unused-parameter
    # -Wundef: an undefined macro in #if silently evaluates to 0. That is how the
    # BX_PLATFORM_* platformData block once vanished and left bgfx with no window
    # handle. Treat it as an error so a missing include cannot hide again.
    -Werror=undef
    # OpenXR structs are idiomatically initialised as {XR_TYPE_...}, which trips
    # this warning for every remaining member.
    -Wno-missing-field-initializers
    $<$<CONFIG:Release>:-O2>
    $<$<CONFIG:Debug>:-g -O0 -DXROS_DEBUG>
)

# ─── Install ─────────────────────────────────────────────────────────────────
install(TARGETS xros-shell DESTINATION /opt/xros/shell)
install(DIRECTORY assets/ DESTINATION /opt/xros/assets)

# ─── xrpkg CLI tool ──────────────────────────────────────────────────────────
add_subdirectory("${CMAKE_CURRENT_SOURCE_DIR}/../tools/xrpkg"
                 "${CMAKE_BINARY_DIR}/tools/xrpkg"
                 EXCLUDE_FROM_ALL)

message(STATUS "XROS Shell configuration complete.")
message(STATUS "  Run: cmake --build . --parallel to compile.")
message(STATUS "  xrpkg packaging tool: cmake --build . --target xrpkg")
