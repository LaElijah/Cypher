cmake_minimum_required(VERSION 3.28)
project(CypherLauncher LANGUAGES CXX)

message(STATUS "Configuring Cypher Multi-Language Workspace...")

# ==========================================
# 1. C++ Formatting (clang-format)
# ==========================================
find_program(CLANG_FORMAT_EXE NAMES clang-format)

if(CLANG_FORMAT_EXE)
    file(GLOB_RECURSE ALL_CXX_SOURCE_FILES CONFIGURE_DEPENDS
        "${CMAKE_CURRENT_SOURCE_DIR}/cypher-engine/src/*.cpp"
        "${CMAKE_CURRENT_SOURCE_DIR}/cypher-engine/src/*.h"
        "${CMAKE_CURRENT_SOURCE_DIR}/cypher-engine/src/*.hpp"
    )

    if(ALL_CXX_SOURCE_FILES)
        add_custom_target(format ALL 
            COMMAND ${CLANG_FORMAT_EXE} -i -style=file ${ALL_CXX_SOURCE_FILES}
            WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
            COMMENT "Formatting C++ source files with clang-format..."
            VERBATIM
        )
    endif()
else()
    message(WARNING "clang-format not found. The 'format' target will not be available.")
endif()

# ==========================================
# 2. C++ Engine Subdirectory
# ==========================================
add_subdirectory(cypher-engine)

# Ensure C++ formatting completes before compiling the C++ target
if(TARGET format AND TARGET Cypher)
    add_dependencies(Cypher format)
endif()

# ==========================================
# 3. C# Tooling, Formatting & Build
# ==========================================
set(CSHARP_PROJECT_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cypher-launcher/cypher-launcher.csproj")

find_program(DOTNET_EXE NAMES "dotnet"
    HINTS "$ENV{HOME}/.dotnet" "/usr/share/dotnet" "/usr/local/share/dotnet"
)

if(NOT DOTNET_EXE)
    message(FATAL_ERROR "Could not find the 'dotnet' CLI tool! Is the .NET SDK installed?")
endif()

add_custom_target(format-csharp ALL
    COMMAND "${DOTNET_EXE}" format "${CSHARP_PROJECT_PATH}"
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
    COMMENT "Running dotnet format on C# project..."
    VERBATIM
)

# Unified target to format both C++ and C# manually
add_custom_target(format-all)
add_dependencies(format-all format-csharp)
if(TARGET format)
    add_dependencies(format-all format)
endif()

add_custom_target(CypherLauncher
    ALL
    COMMAND "${DOTNET_EXE}" build "${CSHARP_PROJECT_PATH}" --configuration $<IF:$<BOOL:$<CONFIG>>,$<CONFIG>,Debug>
    COMMENT "Building C# Application..."
    VERBATIM
)

# Ensure C++ engine and C# formatting finish before building C# app
add_dependencies(CypherLauncher Cypher format-csharp)

set(PUBLISH_DIR "${CMAKE_BINARY_DIR}/publish")

add_custom_target(CypherPublish
    COMMAND "${DOTNET_EXE}" publish "${CSHARP_PROJECT_PATH}"
            --configuration Release
            --output "${PUBLISH_DIR}"
    COMMENT "Publishing C# Application to ${PUBLISH_DIR}..."
    VERBATIM
)

add_dependencies(CypherPublish Cypher format-csharp)
