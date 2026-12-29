juce_add_console_app(ApexDualTape_Headless
    PRODUCT_NAME "${APEX_DISPLAY_NAME}"
    COMPANY_NAME "${APEX_COMPANY_NAME}"
)

juce_generate_juce_header(ApexDualTape_Headless)
add_custom_command(TARGET ApexDualTape_Headless
    POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E echo "copying $<TARGET_FILE:ApexDualTape_Headless> to ${PROJECT_BINARY_DIR}/ApexDualTape"
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:ApexDualTape_Headless> ${PROJECT_BINARY_DIR}/ApexDualTape)

target_sources(ApexDualTape_Headless PRIVATE
    Main.cpp

    Benchmarks.cpp
    ScreenshotHelper.cpp

    UnitTests/UnitTests.cpp
    UnitTests/DeckEditorTest.cpp
    UnitTests/HysteresisOpsTest.cpp
    UnitTests/MixGroupsTest.cpp
    UnitTests/MultiChannelTest.cpp
    UnitTests/SpeedTest.cpp
    UnitTests/STNTest.cpp
    UnitTests/PresetLevelTest.cpp
)

target_include_directories(ApexDualTape_Headless PRIVATE ../)

target_link_libraries(ApexDualTape_Headless PUBLIC
    BinaryData
    ApexDualTape
)

set_target_properties(ApexDualTape_Headless PROPERTIES CXX_VISIBILITY_PRESET hidden)
