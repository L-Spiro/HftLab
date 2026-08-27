cmake_minimum_required(VERSION 3.20)

project(HftLab 
    VERSION 1.0.0
    DESCRIPTION "Low-Latency & High-Frequency Trading Core Systems Laboratory"
    LANGUAGES CXX
)

# Enforce C++20
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Export compile commands for language servers
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Thread support
find_package(Threads REQUIRED)

# -----------------------------------------------------------------------------
# Compiler Flags & Optimization Configuration
# -----------------------------------------------------------------------------
if (MSVC)
    add_compile_options(
        /W4
        /WX
        /permissive-
        /Zc:__cplusplus
        /utf-8
        $<$<CONFIG:Release>:/O2>
        $<$<CONFIG:Release>:/Ob2>
        $<$<CONFIG:Release>:/Oi>
        $<$<CONFIG:Release>:/Ot>
        $<$<CONFIG:Release>:/GL>
        $<$<CONFIG:Release>:/arch:AVX2>
    )
    add_link_options(
        $<$<CONFIG:Release>:/LTCG>
    )
else()
    add_compile_options(
        -Wall
        -Wextra
        -Wpedantic
        -Wshadow
        -Wconversion
        -Werror
        $<$<CONFIG:Release>:-O3>
        $<$<CONFIG:Release>:-march=native>
        $<$<CONFIG:Release>:-flto>
        $<$<CONFIG:Release>:-DNDEBUG>
    )
    add_link_options(
        $<$<CONFIG:Release>:-flto>
    )
endif()

# -----------------------------------------------------------------------------
# File Definitions & IDE Mirroring
# -----------------------------------------------------------------------------
set(SPSC_HEADERS
	include/Common.h
    include/SpscRingBuffer.h
)

set(SPSC_SOURCES
    src/SpscRingBuffer_Main.cpp
)

set(ITCH_HEADERS
	include/Common.h
    include/ItchMessages.h
    include/ItchParser.h
)
set(ITCH_SOURCES
    src/ItchParser_Main.cpp
)

# Force Visual Studio to Mirror the Physical Folder Structure
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/include" PREFIX "Header Files" FILES ${SPSC_HEADERS} ${ITCH_HEADERS})
source_group(TREE "${CMAKE_CURRENT_SOURCE_DIR}/src" PREFIX "Source Files" FILES ${SPSC_SOURCES} ${ITCH_SOURCES})


# -----------------------------------------------------------------------------
# Target Registration Macro
# -----------------------------------------------------------------------------
function(add_hft_experiment _sTargetName _vHeaders _vSources)
    add_executable(${_sTargetName} ${_vHeaders} ${_vSources})
    
    target_link_libraries(${_sTargetName} PRIVATE Threads::Threads)
    target_include_directories(${_sTargetName} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
    
    # Place binaries in bin/
    set_target_properties(${_sTargetName} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endfunction()

# -----------------------------------------------------------------------------
# Algorithm Targets
# -----------------------------------------------------------------------------
add_hft_experiment(SpscRingBufferTest "${SPSC_HEADERS}" "${SPSC_SOURCES}")
add_hft_experiment(ItchParserTest "${ITCH_HEADERS}" "${ITCH_SOURCES}")
