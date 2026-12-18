foreach(V 0 1 2)
    juce_add_console_app(VCA1_EngineTest${V} PRODUCT_NAME "VCA1_EngineTest${V}")
    target_sources(VCA1_EngineTest${V} PRIVATE EngineTest.cpp ../Source/DSP/VcaCompressor.cpp)
    target_include_directories(VCA1_EngineTest${V} PRIVATE ../Source)
    target_compile_definitions(VCA1_EngineTest${V} PRIVATE VCA1_VARIANT=${V} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VCA1_EngineTest${V} PRIVATE juce::juce_dsp juce::juce_graphics juce::juce_recommended_config_flags)

    juce_add_console_app(VCA1_Snapshot${V} PRODUCT_NAME "VCA1_Snapshot${V}")
    target_sources(VCA1_Snapshot${V} PRIVATE Snapshot.cpp
        ../Source/DSP/VcaCompressor.cpp ../Source/PluginProcessor.cpp ../Source/PluginEditor.cpp
        ../Source/GUI/StompLookAndFeel.cpp ../Source/GUI/Vca1Components.cpp)
    target_include_directories(VCA1_Snapshot${V} PRIVATE ../Source)
    target_compile_definitions(VCA1_Snapshot${V} PRIVATE VCA1_VARIANT=${V} JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(VCA1_Snapshot${V} PRIVATE juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endforeach()
