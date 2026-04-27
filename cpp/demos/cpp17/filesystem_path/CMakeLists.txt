add_executable(cpp17_filesystem_path_demo main.cpp)

target_compile_features(cpp17_filesystem_path_demo PRIVATE cxx_std_17)

if(MSVC)
    target_compile_options(cpp17_filesystem_path_demo PRIVATE /utf-8 /W4 /permissive-)
else()
    target_compile_options(cpp17_filesystem_path_demo PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(CMAKE_CONFIGURATION_TYPES)
    set_target_properties(cpp17_filesystem_path_demo PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${CMAKE_BINARY_DIR}/bin/Debug"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${CMAKE_BINARY_DIR}/bin/Release"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${CMAKE_BINARY_DIR}/bin/RelWithDebInfo"
        RUNTIME_OUTPUT_DIRECTORY_MINSIZEREL "${CMAKE_BINARY_DIR}/bin/MinSizeRel"
    )
else()
    set_target_properties(cpp17_filesystem_path_demo PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    )
endif()

