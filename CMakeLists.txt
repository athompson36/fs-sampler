cmake_minimum_required(VERSION 3.24)

project(PadSmith VERSION 0.1.0 LANGUAGES C CXX)

include(FetchContent)
FetchContent_Declare(
    nlohmann_json
    GIT_REPOSITORY https://github.com/nlohmann/json.git
    GIT_TAG v3.11.3
    GIT_SHALLOW TRUE
)
set(JSON_BuildTests OFF CACHE INTERNAL "")
set(JSON_Install OFF CACHE INTERNAL "")
FetchContent_MakeAvailable(nlohmann_json)

# When JUCE is present next to this repo (e.g. fs-tech/SDKs/JUCE) or under /Applications, enable by
# default. CI runners have neither path, so JUCE stays off.
set(PADSMITH_ENABLE_JUCE_DEFAULT OFF)
set(JUCE_SOURCE_DIR_DEFAULT "")
if(APPLE)
    foreach(_padsmith_juce_dir IN ITEMS JUCE Juice)
        get_filename_component(_padsmith_juce_sdk "${CMAKE_SOURCE_DIR}/../SDKs/${_padsmith_juce_dir}" ABSOLUTE)
        if(EXISTS "${_padsmith_juce_sdk}/CMakeLists.txt")
            set(PADSMITH_ENABLE_JUCE_DEFAULT ON)
            set(JUCE_SOURCE_DIR_DEFAULT "${_padsmith_juce_sdk}")
            break()
        endif()
    endforeach()
    if(NOT PADSMITH_ENABLE_JUCE_DEFAULT)
        foreach(_padsmith_juce_dir IN ITEMS JUCE Juice)
            set(_padsmith_juce_apps "/Applications/${_padsmith_juce_dir}")
            if(EXISTS "${_padsmith_juce_apps}/CMakeLists.txt")
                set(PADSMITH_ENABLE_JUCE_DEFAULT ON)
                set(JUCE_SOURCE_DIR_DEFAULT "${_padsmith_juce_apps}")
                break()
            endif()
        endforeach()
    endif()
endif()

option(PADSMITH_ENABLE_JUCE "Build JUCE app shell targets" ${PADSMITH_ENABLE_JUCE_DEFAULT})

set(JUCE_SOURCE_DIR "${JUCE_SOURCE_DIR_DEFAULT}" CACHE PATH
    "Path to JUCE SDK root (contains top-level CMakeLists.txt and modules/)")

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(padsmith_core
    src/core/AppLog.cpp
    src/audio/AudioDeviceService.cpp
    src/audio/AudioEngineFacade.cpp
    src/audio/AudioFileImporter.cpp
    src/audio/InputMonitor.cpp
    src/audio/RecordingEngine.cpp
    src/core/AppIdentity.cpp
    src/models/SessionDto.cpp
    src/models/SessionJson.cpp
    src/models/SessionModels.cpp
    src/app/SessionWorkflow.cpp
    src/app/SessionImportUseCase.cpp
    src/app/SessionFileStore.cpp
    src/app/SessionWaveformQuery.cpp
    src/app/DrumKitBuilder.cpp
    src/app/SessionDrumUseCase.cpp
    src/app/ExportManifestBuilder.cpp
    src/app/SessionExportUseCase.cpp
    src/dsp/WaveformOverview.cpp
    src/dsp/OnsetDetector.cpp
    src/dsp/SegmentExtractor.cpp
    src/dsp/FeatureExtractor.cpp
    src/dsp/DrumPipeline.cpp
    src/dsp/DrumClassifier.cpp
    src/dsp/DrumLayoutStrategy.cpp
    src/edit/TrimFadeMath.cpp
    src/edit/DerivedSampleEditor.cpp
    src/edit/SampleEditorController.cpp
    src/edit/SessionUndoRedo.cpp
    src/edit/PreviewPlaybackPlan.cpp
    src/edit/TrimFadeEditPreviewPipeline.cpp
)

target_include_directories(padsmith_core
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(padsmith_core
    PRIVATE
        nlohmann_json::nlohmann_json
)

target_compile_definitions(padsmith_core
    PRIVATE
        "PADSMITH_VERSION_STRING=\"${PROJECT_VERSION}\""
)

target_compile_options(padsmith_core
    PRIVATE
        -Wall
        -Wextra
        -Wpedantic
)

add_executable(padsmith_cli
    src/main.cpp
)

target_link_libraries(padsmith_cli
    PRIVATE
        padsmith_core
)

enable_testing()

add_executable(app_identity_test
    tests/app_identity_test.cpp
)

target_link_libraries(app_identity_test
    PRIVATE
        padsmith_core
)

add_test(NAME app_identity_test COMMAND app_identity_test)

add_executable(models_test
    tests/models_test.cpp
)

target_link_libraries(models_test
    PRIVATE
        padsmith_core
)

add_test(NAME models_test COMMAND models_test)

add_executable(session_dto_test
    tests/session_dto_test.cpp
)

target_link_libraries(session_dto_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_dto_test COMMAND session_dto_test)

add_executable(session_json_test
    tests/session_json_test.cpp
)

target_link_libraries(session_json_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_json_test COMMAND session_json_test)

add_executable(session_file_store_test
    tests/session_file_store_test.cpp
)

target_link_libraries(session_file_store_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_file_store_test COMMAND session_file_store_test)

add_executable(pad_validation_test
    tests/pad_validation_test.cpp
)

target_link_libraries(pad_validation_test
    PRIVATE
        padsmith_core
)

add_test(NAME pad_validation_test COMMAND pad_validation_test)

add_executable(audio_device_service_test
    tests/audio_device_service_test.cpp
)

target_link_libraries(audio_device_service_test
    PRIVATE
        padsmith_core
)

add_test(NAME audio_device_service_test COMMAND audio_device_service_test)

add_executable(recording_engine_test
    tests/recording_engine_test.cpp
)

target_link_libraries(recording_engine_test
    PRIVATE
        padsmith_core
)

add_test(NAME recording_engine_test COMMAND recording_engine_test)

add_executable(input_monitor_test
    tests/input_monitor_test.cpp
)

target_link_libraries(input_monitor_test
    PRIVATE
        padsmith_core
)

add_test(NAME input_monitor_test COMMAND input_monitor_test)

add_executable(audio_engine_facade_test
    tests/audio_engine_facade_test.cpp
)

target_link_libraries(audio_engine_facade_test
    PRIVATE
        padsmith_core
)

add_test(NAME audio_engine_facade_test COMMAND audio_engine_facade_test)

add_executable(session_workflow_test
    tests/session_workflow_test.cpp
)

target_link_libraries(session_workflow_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_workflow_test COMMAND session_workflow_test)

add_executable(waveform_overview_test
    tests/waveform_overview_test.cpp
)

target_link_libraries(waveform_overview_test
    PRIVATE
        padsmith_core
)

add_test(NAME waveform_overview_test COMMAND waveform_overview_test)

add_executable(session_import_use_case_test
    tests/session_import_use_case_test.cpp
)

target_link_libraries(session_import_use_case_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_import_use_case_test COMMAND session_import_use_case_test)

add_executable(trim_fade_math_test
    tests/trim_fade_math_test.cpp
)

target_link_libraries(trim_fade_math_test
    PRIVATE
        padsmith_core
)

add_test(NAME trim_fade_math_test COMMAND trim_fade_math_test)

add_executable(trim_fade_edit_preview_pipeline_test
    tests/trim_fade_edit_preview_pipeline_test.cpp
)

target_link_libraries(trim_fade_edit_preview_pipeline_test
    PRIVATE
        padsmith_core
)

add_test(NAME trim_fade_edit_preview_pipeline_test COMMAND trim_fade_edit_preview_pipeline_test)

add_executable(session_waveform_query_test
    tests/session_waveform_query_test.cpp
)

target_link_libraries(session_waveform_query_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_waveform_query_test COMMAND session_waveform_query_test)

add_executable(derived_sample_editor_test
    tests/derived_sample_editor_test.cpp
)

target_link_libraries(derived_sample_editor_test
    PRIVATE
        padsmith_core
)

add_test(NAME derived_sample_editor_test COMMAND derived_sample_editor_test)

add_executable(sample_editor_controller_test
    tests/sample_editor_controller_test.cpp
)

target_link_libraries(sample_editor_controller_test
    PRIVATE
        padsmith_core
)

add_test(NAME sample_editor_controller_test COMMAND sample_editor_controller_test)

add_executable(session_undo_redo_test
    tests/session_undo_redo_test.cpp
)

target_link_libraries(session_undo_redo_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_undo_redo_test COMMAND session_undo_redo_test)

add_executable(preview_playback_plan_test
    tests/preview_playback_plan_test.cpp
)

target_link_libraries(preview_playback_plan_test
    PRIVATE
        padsmith_core
)

add_test(NAME preview_playback_plan_test COMMAND preview_playback_plan_test)

add_executable(onset_detector_test
    tests/onset_detector_test.cpp
)

target_link_libraries(onset_detector_test
    PRIVATE
        padsmith_core
)

add_test(NAME onset_detector_test COMMAND onset_detector_test)

add_executable(segment_extractor_test
    tests/segment_extractor_test.cpp
)

target_link_libraries(segment_extractor_test
    PRIVATE
        padsmith_core
)

add_test(NAME segment_extractor_test COMMAND segment_extractor_test)

add_executable(feature_extractor_test
    tests/feature_extractor_test.cpp
)

target_link_libraries(feature_extractor_test
    PRIVATE
        padsmith_core
)

add_test(NAME feature_extractor_test COMMAND feature_extractor_test)

add_executable(drum_pipeline_test
    tests/drum_pipeline_test.cpp
)

target_link_libraries(drum_pipeline_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_pipeline_test COMMAND drum_pipeline_test)

add_executable(drum_classifier_test
    tests/drum_classifier_test.cpp
)

target_link_libraries(drum_classifier_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_classifier_test COMMAND drum_classifier_test)

add_executable(drum_pipeline_classified_test
    tests/drum_pipeline_classified_test.cpp
)

target_link_libraries(drum_pipeline_classified_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_pipeline_classified_test COMMAND drum_pipeline_classified_test)

add_executable(drum_layout_strategy_test
    tests/drum_layout_strategy_test.cpp
)

target_link_libraries(drum_layout_strategy_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_layout_strategy_test COMMAND drum_layout_strategy_test)

add_executable(drum_pipeline_assign_test
    tests/drum_pipeline_assign_test.cpp
)

target_link_libraries(drum_pipeline_assign_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_pipeline_assign_test COMMAND drum_pipeline_assign_test)

add_executable(drum_kit_builder_test
    tests/drum_kit_builder_test.cpp
)

target_link_libraries(drum_kit_builder_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_kit_builder_test COMMAND drum_kit_builder_test)

add_executable(drum_kit_builder_pipeline_test
    tests/drum_kit_builder_pipeline_test.cpp
)

target_link_libraries(drum_kit_builder_pipeline_test
    PRIVATE
        padsmith_core
)

add_test(NAME drum_kit_builder_pipeline_test COMMAND drum_kit_builder_pipeline_test)

add_executable(session_drum_use_case_test
    tests/session_drum_use_case_test.cpp
)

target_link_libraries(session_drum_use_case_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_drum_use_case_test COMMAND session_drum_use_case_test)

add_executable(export_manifest_builder_test
    tests/export_manifest_builder_test.cpp
)

target_link_libraries(export_manifest_builder_test
    PRIVATE
        padsmith_core
)

add_test(NAME export_manifest_builder_test COMMAND export_manifest_builder_test)

add_executable(session_export_use_case_test
    tests/session_export_use_case_test.cpp
)

target_link_libraries(session_export_use_case_test
    PRIVATE
        padsmith_core
)

add_test(NAME session_export_use_case_test COMMAND session_export_use_case_test)

if(PADSMITH_ENABLE_JUCE)
    if(NOT JUCE_SOURCE_DIR)
        message(FATAL_ERROR "PADSMITH_ENABLE_JUCE=ON requires JUCE_SOURCE_DIR to point at JUCE checkout.")
    endif()
    add_subdirectory(${JUCE_SOURCE_DIR} juce)
    message(STATUS "JUCE configured from: ${JUCE_SOURCE_DIR}")

    juce_add_gui_app(padsmith_app
        PRODUCT_NAME "PadSmith"
        VERSION ${PROJECT_VERSION}
        COMPANY_NAME "PadSmith"
        BUNDLE_ID com.padsmith.app
        DOCUMENT_EXTENSIONS json
    )

    target_sources(padsmith_app
        PRIVATE
            src/juce/Main.cpp
            src/juce/MainComponent.cpp
            src/juce/PadSmithModel.cpp
            src/juce/JuceAudioFileImporter.cpp
            src/juce/PadGridComponent.cpp
            src/juce/PadPreviewAudio.cpp
            src/juce/RecentSessionPaths.cpp
    )

    target_include_directories(padsmith_app
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/src/juce
    )

    target_compile_definitions(padsmith_app
        PRIVATE
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
            JUCE_APPLICATION_NAME_STRING="$<TARGET_PROPERTY:padsmith_app,JUCE_PRODUCT_NAME>"
            JUCE_APPLICATION_VERSION_STRING="$<TARGET_PROPERTY:padsmith_app,JUCE_VERSION>"
    )

    target_link_libraries(padsmith_app
        PRIVATE
            juce::juce_gui_extra
            juce::juce_audio_formats
            juce::juce_audio_devices
            juce::juce_data_structures
            padsmith_core
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_lto_flags
            juce::juce_recommended_warning_flags
    )
endif()
