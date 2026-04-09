cmake_minimum_required(VERSION 3.15)
project(KnobDesign VERSION 1.0.0)

add_subdirectory(/Applications/JUCE /tmp/juce-knobdesign EXCLUDE_FROM_ALL)

juce_add_gui_app(KnobDesign
    PRODUCT_NAME "KnobDesign"
)

target_sources(KnobDesign PRIVATE Source/Main.cpp)

juce_generate_juce_header(KnobDesign)

target_compile_definitions(KnobDesign PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
)

target_link_libraries(KnobDesign PRIVATE
    juce::juce_gui_basics
    juce::juce_graphics
    juce::juce_recommended_config_flags
)
