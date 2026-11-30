file(GLOB_RECURSE SOURCES *.cpp)

set(IS_DEBUG FALSE)

if (CMAKE_BUILD_TYPE STREQUAL "Debug")
    set(IS_DEBUG TRUE)
endif()


if (WIN32)
    set(RESOURCES_RC_PATH "${PROJECT_SOURCE_DIR}/src/resources/app.rc")
       
    # disable console 
    if (NOT IS_DEBUG)
        # setup executable for win32
        add_executable(VisionApp WIN32 
            ${SOURCES}
            ${RESOURCES_RC_PATH}
        )
        if (MSVC) 
            target_link_options(VisionApp PRIVATE /ENTRY:mainCRTStartup)
        elseif(MINGW)
            target_link_options(VisionApp PRIVATE -mwindows)  
        endif()
    else()
        add_executable(VisionApp 
            ${SOURCES}
            ${RESOURCES_RC_PATH}
        )
    endif()
else()
    # Window icon is embedded in the code (application/window.cpp),
    # desktop/menu icon is installed via install() rules at the end of this file
    add_executable(VisionApp ${SOURCES})

    # Generate embedded icon data (resources/app_icon_data.h) from app.ico if it's missing.
    # To regenerate after changing app.ico, just delete the header.
    set(ICON_DATA_HEADER "${PROJECT_SOURCE_DIR}/src/resources/app_icon_data.h")
    if (NOT EXISTS "${ICON_DATA_HEADER}")
        find_package(Python3 REQUIRED COMPONENTS Interpreter)
        message(STATUS "Generating ${ICON_DATA_HEADER}")
        execute_process(
            COMMAND "${Python3_EXECUTABLE}"
                    "${PROJECT_SOURCE_DIR}/src/resources/gen_icon_data.py"
                    "${PROJECT_SOURCE_DIR}/src/resources/app.ico"
                    "${ICON_DATA_HEADER}"
            RESULT_VARIABLE ICON_GEN_RESULT
            ERROR_VARIABLE ICON_GEN_ERROR
        )
        if (NOT ICON_GEN_RESULT EQUAL 0)
            message(FATAL_ERROR "Failed to generate app_icon_data.h: ${ICON_GEN_ERROR}")
        endif()
    endif()
endif()

target_include_directories(VisionApp PUBLIC 
    ${VISION_SOURCES_DIR}
    ${glew_SOURCE_DIR}/include
    ${imgui_SOURCE_DIR}
    ${imgui_SOURCE_DIR}/backends
)

target_compile_features(VisionApp PRIVATE cxx_std_20)
target_link_libraries(VisionApp
    PRIVATE
        glm::glm
        glfw
        libglew_static
        imgui
        stb
)

if (IS_DEBUG) 
    target_compile_definitions(VisionApp PRIVATE 
        GLEW_STATIC
        USE_STD_FILESYSTEM
        DEBUG
    )
else()
    target_compile_definitions(VisionApp PRIVATE 
        GLEW_STATIC
        USE_STD_FILESYSTEM
    )
endif()

if (MSVC)
    target_compile_options(VisionApp PRIVATE /W4)
else()
    target_compile_options(VisionApp PRIVATE -Wall -Wextra -Wpedantic)
endif()

set(BUILD_FONTS_DIR "${CMAKE_CURRENT_BINARY_DIR}/fonts")
set(SOURCES_RESOURCES_FONTS_DIR "${PROJECT_SOURCE_DIR}/src/resources/fonts")

add_custom_target(CopyFonts ALL
    COMMAND ${CMAKE_COMMAND} -E make_directory "${BUILD_FONTS_DIR}"
    COMMAND ${CMAKE_COMMAND} -E copy_directory "${SOURCES_RESOURCES_FONTS_DIR}" "${BUILD_FONTS_DIR}"
    COMMENT "Copying TTF files... to ${BUILD_FONTS_DIR}"
)

add_dependencies(VisionApp CopyFonts)

if (UNIX AND NOT APPLE)
    include(GNUInstallDirs)
    set(LINUX_RES_DIR "${PROJECT_SOURCE_DIR}/src/resources/linux")

    install(FILES "${LINUX_RES_DIR}/vision.desktop"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    install(DIRECTORY "${LINUX_RES_DIR}/icons/hicolor"
        DESTINATION "${CMAKE_INSTALL_DATADIR}/icons")
endif()