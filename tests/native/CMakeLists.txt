cmake_minimum_required(VERSION 3.16)
project(DenimulatorNativeRandomizerTest LANGUAGES CXX)
find_package(Qt6 REQUIRED COMPONENTS Widgets)
add_executable(NativeRandomizerTest ../native_randomizer.cpp)
target_compile_features(NativeRandomizerTest PRIVATE cxx_std_20)
target_link_libraries(NativeRandomizerTest PRIVATE Qt6::Widgets)
if(MSVC)
    # Match the shadowing errors enabled by the full emulator build.
    target_compile_options(NativeRandomizerTest PRIVATE /we4456 /we4457 /we4458 /we4459)
else()
    target_compile_options(NativeRandomizerTest PRIVATE -Wshadow -Werror=shadow)
endif()
# Share build/randomizer with the packaging step.
set_target_properties(NativeRandomizerTest PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/..")
