cmake_minimum_required(VERSION 3.22)
project(BateriaEletronicaApp VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if (DEFINED JUCE_DIR)
    set(JUCE_ROOT "${JUCE_DIR}")
elseif(DEFINED ENV{JUCE_DIR})
    set(JUCE_ROOT "$ENV{JUCE_DIR}")
elseif(EXISTS "C:/dev/JUCE/CMakeLists.txt")
    set(JUCE_ROOT "C:/dev/JUCE")
else()
    message(FATAL_ERROR "Defina JUCE_DIR apontando para a pasta raiz do JUCE.")
endif()

add_subdirectory("${JUCE_ROOT}" "${CMAKE_BINARY_DIR}/JUCE")

juce_add_gui_app(BateriaEletronicaApp
    PRODUCT_NAME "Bateria Eletronica App"
)

target_sources(BateriaEletronicaApp
    PRIVATE
        Source/Main.cpp
        Source/MainComponent.cpp
        Source/MainComponent.h
        Source/SerialManager.cpp
        Source/SerialManager.h
)

target_compile_definitions(BateriaEletronicaApp
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
)

target_link_libraries(BateriaEletronicaApp
    PRIVATE
        juce::juce_gui_extra
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
