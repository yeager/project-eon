cmake_minimum_required(VERSION 3.20)
project(project_eon VERSION 0.1.12 LANGUAGES C CXX)

option(EON_DEVELOPER_RESOURCE_FALLBACKS
    "Allow launcher resource lookup to fall back to the source checkout" OFF)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # The recovered runtime contains many separately packaged inline services.
    set_source_files_properties(src/engine/release_runtime.cpp PROPERTIES COMPILE_OPTIONS /bigobj)
endif()

# iPadOS IPAs are self-contained application bundles. Build all dependencies
# fetched below statically for that target; package-ipa.sh deliberately never
# invents or omits a Frameworks directory. Desktop targets retain their shared
# SDL runtime libraries for the existing DEB/RPM/Windows/macOS packagers.
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "15.0" CACHE STRING "" FORCE)
endif()

find_package(SDL3 CONFIG REQUIRED)
find_package(ZLIB REQUIRED)
include(FetchContent)
find_package(SDL3_image CONFIG QUIET)
if(NOT SDL3_image_FOUND)
    set(SDLIMAGE_INSTALL OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_SAMPLES OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TESTS OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_AVIF OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_GIF OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_JPG OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_JXL OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_TIF OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_WEBP OFF CACHE BOOL "" FORCE)
    set(SDLIMAGE_XCF OFF CACHE BOOL "" FORCE)
    if(UNIX AND NOT APPLE)
        # AppImage dependency inspection must see libpng in ELF DT_NEEDED.
        # Runtime dlopen would otherwise hide the PNG decoder from packaging.
        set(SDLIMAGE_PNG_LIBPNG ON CACHE BOOL "" FORCE)
        set(SDLIMAGE_PNG_SHARED OFF CACHE BOOL "" FORCE)
    endif()
    # Project Eon loads its launcher cards through SDL_image at run time. Be
    # explicit about desktop shared libraries so their packagers can stage
    # them, while iPadOS retains its self-contained static application.
    if(NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
        set(BUILD_SHARED_LIBS ON CACHE BOOL "" FORCE)
    endif()
    # CI supplies zlib as an installed dependency. The release tarball does
    # not include SDL_image's vendored third-party source tree, so never ask
    # CMake to use it as a fallback.
    set(SDLIMAGE_VENDORED OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(SDL3_image
        URL https://github.com/libsdl-org/SDL_image/releases/download/release-3.4.4/SDL3_image-3.4.4.tar.gz
        URL_HASH SHA256=29751304a13d25ac513f24305fa25b06a6edd9607718c90129b8350d35fc5573
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_MakeAvailable(SDL3_image)
endif()

# SDL_ttf's source archive intentionally omits its FreeType/HarfBuzz gitlinks.
# The portable iPadOS/macOS/Windows routes fetch all three source snapshots by
# immutable object ID and SHA-256, then stage the two explicitly pinned
# dependencies in SDL_ttf's expected source tree. This avoids CMake's
# `GIT_SHALLOW` fallback to `--no-single-branch`, which fetches the whole
# SDL_ttf history when resolving a raw commit. Linux packages use their
# declared distribution dependencies and therefore do not fetch unused
# vendored copies.
# Linux packages link SDL_ttf against distribution FreeType/HarfBuzz rather
# than embedding those libraries. Desktop builds on macOS/Windows retain the
# pinned portable fallback because their packaging routes have no compatible
# system dependency contract.
if(UNIX AND NOT APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set(SDLTTF_VENDORED OFF CACHE BOOL "" FORCE)
else()
    set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
endif()
set(SDLTTF_HARFBUZZ ON CACHE BOOL "" FORCE)
set(SDLTTF_PLUTOSVG OFF CACHE BOOL "" FORCE)
set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLTTF_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SDL3_ttf
    URL https://codeload.github.com/libsdl-org/SDL_ttf/tar.gz/a1ce3670aec736ecbf0936c43f2f0cc53aa61e5b
    URL_HASH SHA256=5024f953a5ce207e87ae73e09644ec3e5357d9907952209035b88bdaeac7edeb
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
if(SDLTTF_VENDORED)
    FetchContent_Declare(eon_sdl3_ttf_freetype
        URL https://codeload.github.com/libsdl-org/freetype/tar.gz/9973564cfa63763a3e4ac67c09147899539b1e07
        URL_HASH SHA256=026a05a49d114a1235d2926f4c03a9330e4b1a6efe7c217ec9607904c32907d4
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
    FetchContent_Declare(eon_sdl3_ttf_harfbuzz
        URL https://codeload.github.com/libsdl-org/harfbuzz/tar.gz/564bf9818a18709776856533829c0c04950773d6
        URL_HASH SHA256=a448dd6c22d8e1e1cf39438c662251c1f97f810b8780eed4a6d6ada948c99ddc
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
    )
endif()
# FetchContent_MakeAvailable would add SDL_ttf before its portable gitlinks
# can be staged. Populate the verified source snapshots first, then add it.
if(POLICY CMP0169)
    cmake_policy(SET CMP0169 OLD)
endif()
FetchContent_Populate(SDL3_ttf)
if(SDLTTF_VENDORED)
    FetchContent_Populate(eon_sdl3_ttf_freetype)
    FetchContent_Populate(eon_sdl3_ttf_harfbuzz)
    file(COPY "${eon_sdl3_ttf_freetype_SOURCE_DIR}/"
        DESTINATION "${sdl3_ttf_SOURCE_DIR}/external/freetype")
    file(COPY "${eon_sdl3_ttf_harfbuzz_SOURCE_DIR}/"
        DESTINATION "${sdl3_ttf_SOURCE_DIR}/external/harfbuzz")
endif()
add_subdirectory("${sdl3_ttf_SOURCE_DIR}" "${sdl3_ttf_BINARY_DIR}" EXCLUDE_FROM_ALL)

add_executable(project-eon
    src/main.cpp
    src/launcher_resource_verification.cpp
    src/display_geometry.cpp
    src/launcher_text.cpp
    src/platform/resource_paths.cpp
    src/i18n.cpp
    src/game_text_localization.cpp
    src/launcher.cpp
    src/presentation_preferences.cpp
    src/presentation/modern_presentation_pipeline.cpp
    src/engine/deuteros_amiga_opening.cpp
    src/engine/deuteros_amiga_bootstrap_frame.cpp
    src/engine/millennium_amiga_bootstrap_frame.cpp
    src/engine/deuteros_amiga_main_stage_frame.cpp
    src/engine/bounded_memory_transfer.cpp
    src/engine/native_runtime_memory.cpp
    src/engine/deuteros_amiga_opening_runner.cpp
    src/engine/deuteros_amiga_title_bootstrap_session.cpp
    src/engine/deuteros_amiga_title_exec_boundary_session.cpp
    src/engine/deuteros_amiga_exec_compatibility_service.cpp
    src/engine/deuteros_amiga_find_task_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_add_port_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_graphics_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_post_exec_graphics_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_input_device_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_input_selection_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_title_hit_selection_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_trackdisk_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_input_device_eon_event_adapter.cpp
    src/engine/deuteros_amiga_response_queue_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_title_initializer_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_title_planar_command_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_title_startup_eon_compatibility_service.cpp
    src/engine/deuteros_amiga_title_display_trace_session.cpp
    src/engine/deuteros_amiga_title_planar_patch.cpp
    src/engine/deuteros_amiga_title_program_entry_session.cpp
    src/engine/menu_runtime_launch.cpp
    src/engine/native_session_controller.cpp
    src/engine/runtime_host.cpp
    src/engine/release_runtime.cpp
    src/engine/release_runtime_capability.cpp
    src/engine/runtime_presentation.cpp
    src/engine/runtime_session.cpp
    src/engine/deuteros_amiga_title_stage_session.cpp
    src/engine/deuteros_amiga_paula.cpp
    src/engine/millennium_dos_pc_speaker.cpp
    src/engine/millennium_dos_sibm_sample_playback.cpp
    src/engine/millennium_dos_sibm_startup_eon_compatibility_service.cpp
    src/engine/millennium_dos_sibm_voice_load_eon_service.cpp
    src/engine/deuteros_atari_bootstrap_session.cpp
    src/engine/deuteros_atari_display_return_service.cpp
    src/engine/deuteros_atari_intro_checksum.cpp
    src/engine/deuteros_atari_intro_raster.cpp
    src/platform/atari_st_frame.cpp
    src/engine/millennium_dos_sound_selection_session.cpp
    src/engine/millennium_dos_sound_driver_load_session.cpp
    src/engine/millennium_dos_video_driver_load_session.cpp
    src/engine/millennium_dos_video_driver_eon_compatibility.cpp
    src/engine/millennium_dos_video_function_zero_session.cpp
    src/engine/millennium_dos_video_function_zero_eon_compatibility.cpp
    src/engine/millennium_dos_sdl_framebuffer.cpp
    src/engine/millennium_dos_video_function_four_eon_compatibility.cpp
    src/engine/millennium_dos_video_function_nineteen_eon_compatibility.cpp
    src/engine/millennium_dos_virtual_vga_eon_palette.cpp
    src/engine/millennium_dos_title_memory_eon_compatibility.cpp
    src/engine/millennium_dos_title_file_eon_compatibility.cpp
    src/engine/millennium_dos_title_library_read_eon_compatibility.cpp
    src/engine/millennium_dos_virtual_vga_eon_palette_block.cpp
    src/engine/millennium_dos_title_dos_vector_zero_eon_compatibility.cpp
    src/engine/millennium_dos_title_virtual_dos_vector_policy_eon.cpp
    src/engine/millennium_dos_title_int15_eon_no_cassette_service.cpp
    src/engine/millennium_dos_title_keyboard_eon_compatibility_service.cpp
    src/engine/millennium_dos_title_timer_eon_compatibility_service.cpp
    src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
    src/engine/millennium_dos_video_function_six_clip_session.cpp
    src/engine/millennium_dos_video_function_six_ega_address_session.cpp
    src/engine/millennium_dos_video_function_six_ega_register_select_session.cpp
    src/engine/millennium_dos_video_function_six_ega_prepare_session.cpp
    src/engine/millennium_dos_video_function_six_ega_address_call_session.cpp
    src/engine/millennium_dos_video_function_six_ega_lookup_session.cpp
    src/engine/millennium_dos_video_function_six_ega_alignment_session.cpp
    src/engine/millennium_dos_video_function_six_ega_setup_session.cpp
    src/engine/millennium_dos_video_function_six_ega_plane_copy_session.cpp
    src/engine/millennium_dos_ega_latch_xchg.cpp
    src/engine/millennium_dos_ega_unaligned_copy_session.cpp
    src/engine/millennium_dos_ega_unaligned_entry_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_table_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_pointer_setup_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_register_setup_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_caller_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_overlay_call_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_copy_loop_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_copy_memory_session.cpp
    src/engine/millennium_dos_video_function_six_mcga_overlay_loop_session.cpp
    src/engine/millennium_dos_video_function_31_session.cpp
    src/engine/millennium_dos_video_function_13_session.cpp
    src/engine/millennium_dos_video_function_13_interrupt_session.cpp
    src/engine/millennium_dos_int93_text_session.cpp
    src/engine/millennium_dos_paragraph_arena.cpp
    src/engine/millennium_dos_compatibility_runner.cpp
    src/engine/millennium_dos_title_exec_entry_session.cpp
    src/engine/millennium_dos_title_child_compatibility_service.cpp
    src/engine/millennium_dos_game_com_compatibility_service.cpp
    src/engine/millennium_dos_game_function_four_eon_compatibility_service.cpp
    src/engine/millennium_dos_post_gx_video_dispatch_eon.cpp
    src/engine/millennium_dos_post_gx_mode_check_eon.cpp
    src/engine/millennium_dos_post_gx_video_setup_eon.cpp
    src/engine/millennium_dos_post_gx_palette_eon.cpp
    src/engine/millennium_dos_post_gx_palette_return_eon.cpp
    src/engine/millennium_dos_post_gx_buffer_setup_eon.cpp
    src/engine/millennium_dos_post_gx_buffer_return_eon.cpp
    src/engine/millennium_dos_post_gx_index_setup_eon.cpp
    src/engine/millennium_dos_post_gx_record_load_eon.cpp
    src/engine/millennium_dos_post_gx_record_render_eon.cpp
    src/engine/millennium_dos_post_gx_caller_preparation_eon.cpp
    src/engine/millennium_dos_post_gx_ega_bridge_eon.cpp
    src/engine/millennium_dos_post_gx_mcga_setup_eon.cpp
    src/engine/millennium_dos_post_gx_ega_copy_eon.cpp
    src/engine/millennium_dos_post_gx_ega_return_eon.cpp
    src/engine/millennium_dos_post_gx_changed_dispatch_eon.cpp
    src/engine/millennium_dos_post_gx_changed_video_return_eon.cpp
    src/engine/millennium_dos_post_gx_final_video_return_eon.cpp
    src/engine/millennium_dos_post_gx_mcga_video_workspace_eon.cpp
    src/engine/millennium_dos_post_gx_local_return_eon.cpp
    src/engine/millennium_dos_post_gx_table_call_eon.cpp
    src/engine/millennium_dos_gx_mode4_planar.cpp
    src/engine/millennium_dos_gx_type_two_decode.cpp
    src/engine/millennium_dos_title_initialization_session.cpp
    src/engine/millennium_dos_title_mcga_function_nineteen_eon.cpp
    src/engine/millennium_dos_title_mcga_dispatch_eon.cpp
    src/engine/millennium_dos_title_session.cpp
    src/engine/millennium_dos_title_to_game_session.cpp
    src/engine/millennium_dos_game_session.cpp
    src/engine/millennium_dos_native_process.cpp
    src/engine/millennium_dos_native_process_admission.cpp
    src/engine/millennium_dos_startup_memory_eon_compatibility_service.cpp
    src/engine/millennium_dos_startup_static_data_eon_compatibility_service.cpp
    src/engine/millennium_dos_startup_allocations_eon_compatibility_service.cpp
    src/engine/millennium_dos_post_overlay_loop_session.cpp
    src/engine/millennium_dos_function_dispatch_admission.cpp
    src/engine/millennium_dos_owned_function_diagnostics.cpp
    src/engine/millennium_dos_tenth_function_session.cpp
    src/engine/millennium_dos_seventh_function_session.cpp
    src/engine/millennium_dos_sixth_function_session.cpp
    src/engine/millennium_dos_eighth_function_session.cpp
    src/engine/millennium_dos_ninth_function_session.cpp
    src/engine/millennium_dos_ninth_function_handoff_session.cpp
    src/engine/millennium_dos_fourth_function_session.cpp
    src/engine/millennium_dos_fifth_function_session.cpp
    src/engine/millennium_dos_third_function_session.cpp
    src/engine/millennium_dos_first_function_session.cpp
    src/engine/millennium_dos_second_function_session.cpp
    src/engine/millennium_dos_second_function_callback_session.cpp
    src/engine/millennium_dos_bdf_service_session.cpp
    src/engine/millennium_dos_bdf_mode_two_session.cpp
    src/engine/millennium_dos_bdf_other_mode_session.cpp
    src/engine/millennium_dos_shared_helper_session.cpp
    src/engine/millennium_dos_gx_overlay_adapter_session.cpp
    src/engine/millennium_dos_gx_startup_session.cpp
    src/engine/millennium_dos_gx_startup_trace_admission.cpp
    src/engine/millennium_dos_title_handoff_trace_admission.cpp
    src/engine/millennium_dos_save_session.cpp
    src/engine/millennium_atari_bootstrap_session.cpp
    src/engine/atari_st_prg_load_session.cpp
    src/engine/millennium_atari_read_only_gemdos_session.cpp
    src/engine/millennium_atari_config_consumer_session.cpp
    src/engine/millennium_atari_post_config_entry_session.cpp
    src/engine/millennium_amiga_bootstrap_session.cpp
    src/engine/millennium_amiga_bootstrap_relocator_session.cpp
    src/data/amiga_adf.cpp
    src/data/amiga_ofs.cpp
    src/data/atari_st_prg.cpp
    src/data/atari_st_stx.cpp
    src/data/creative_voice.cpp
    src/data/millennium_dos_voice_bank.cpp
    src/data/deuteros_amiga_bundle.cpp
    src/data/deuteros_amiga_data_disk.cpp
    src/data/deuteros_amiga_audio.cpp
    src/data/deuteros_amiga_interrupt_worker.cpp
    src/data/deuteros_amiga_vblank_callback.cpp
    src/data/deuteros_amiga_channel_vm.cpp
    src/data/deuteros_amiga_alternate_renderer.cpp
    src/data/deuteros_amiga_frame.cpp
    src/data/deuteros_amiga_loader.cpp
    src/data/deuteros_amiga_title_stage.cpp
    src/data/deuteros_amiga_title_zero_response_loop.cpp
    src/data/deuteros_amiga_reference_trace.cpp
    src/data/deuteros_amiga_main_stage_reference_trace.cpp
    src/data/deuteros_amiga_title_display_reference_trace.cpp
    src/data/deuteros_amiga_title_bridge_reference_trace.cpp
    src/data/deuteros_atari_boot.cpp
    src/data/deuteros_atari_reference_trace.cpp
    src/data/deuteros_atari_stage.cpp
    src/data/fat12.cpp
    src/data/millennium_dos_bitmap.cpp
    src/data/millennium_control_text.cpp
    src/data/millennium_dos_game_data.cpp
    src/data/millennium_dos_game_flow.cpp
    src/data/millennium_dos_gameplay_screen.cpp
    src/data/millennium_dos_gx_catalog.cpp
    src/data/millennium_dos_last_screen.cpp
    src/data/millennium_save_comparison.cpp
    src/data/modern_asset_pack.cpp
    src/data/modern_pixel_reconstruction.cpp
    src/data/millennium_dos_lib.cpp
    src/data/millennium_dos_title_flow.cpp
    src/data/millennium_dos_title_exit.cpp
    src/data/millennium_dos_title_transition.cpp
    src/data/millennium_dos_title_presentation.cpp
    src/data/millennium_dos_video_driver.cpp
    src/data/millennium_dos_text_driver.cpp
    src/data/millennium_dos_sound_driver.cpp
    src/data/millennium_dos_reference_trace.cpp
    src/data/millennium_amiga_reference_trace.cpp
    src/data/millennium_amiga_loader.cpp
    src/data/reference_trace.cpp
    src/data/reference_trace_registry.cpp
    src/data/function_map.cpp
    src/data/recovery_map.cpp
    src/data/runtime_diagnostics.cpp
    src/data/release_manifest.cpp
    src/data/native_code_image_admission.cpp
    src/engine/native_code_image_diagnostics.cpp
    src/data/static_control_flow.cpp
    src/data/startup_boundary.cpp
    src/data/sha256.cpp
    src/data/zip_archive.cpp
    src/platform/game_data.cpp
    src/platform/platform_coverage.cpp
)
target_include_directories(project-eon PRIVATE src)
target_compile_definitions(project-eon PRIVATE
    EON_PROJECT_VERSION="${PROJECT_VERSION}"
    EON_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}")
if(EON_DEVELOPER_RESOURCE_FALLBACKS)
    target_compile_definitions(project-eon PRIVATE
        EON_DEVELOPER_RESOURCE_FALLBACKS=1
        EON_LOCALE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/po")
endif()
target_link_libraries(project-eon PRIVATE SDL3::SDL3 SDL3_image::SDL3_image SDL3_ttf::SDL3_ttf ZLIB::ZLIB)

# The native preservation suite exercises every runtime module except the SDL
# entry point.  Derive that module set from the shipped target instead of
# maintaining a second hand-written source list: a new recovered parser or
# session cannot be linked into the application while silently escaping the
# native test binary.  Capture this before iPad-only bundle resources are
# added below, since those are application packaging inputs, not C++ modules.
get_target_property(EON_RUNTIME_SOURCES project-eon SOURCES)
list(REMOVE_ITEM EON_RUNTIME_SOURCES src/main.cpp)
list(FILTER EON_RUNTIME_SOURCES EXCLUDE REGEX "(^|/)launcher_resource_verification\\.cpp$")

# iPadOS uses the same SDL3 code as the desktop builds, with Project Eon's
# own cards and catalogs embedded as resources. Supplied game archives are
# deliberately not copied into the application bundle or IPA.
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    set_target_properties(project-eon PROPERTIES
        MACOSX_BUNDLE TRUE
        MACOSX_BUNDLE_BUNDLE_NAME "Project Eon"
        MACOSX_BUNDLE_GUI_IDENTIFIER "com.yeager.projecteon"
        MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/packaging/ios/Info.plist.in"
        XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "2"
        XCODE_ATTRIBUTE_IPHONEOS_DEPLOYMENT_TARGET "15.0"
        XCODE_ATTRIBUTE_CODE_SIGNING_ALLOWED "NO"
    )
    foreach(resource IN ITEMS
        assets/cards/millennium.png
        assets/cards/deuteros.png
        assets/cards/dos-platform-v1.png
        assets/cards/amiga-platform-v1.png
        assets/cards/atari-st-platform-v1.png
        assets/cards/original-profile-v1.png
        assets/cards/modern-profile-v1.png
        assets/cards/custom-profile-v1.png)
        set_source_files_properties("${resource}" PROPERTIES
            MACOSX_PACKAGE_LOCATION "Resources/assets/cards")
        target_sources(project-eon PRIVATE "${resource}")
    endforeach()
    set_source_files_properties("assets/branding/project-eon-logo-v2.png" PROPERTIES
        MACOSX_PACKAGE_LOCATION "Resources/assets/branding")
    target_sources(project-eon PRIVATE "assets/branding/project-eon-logo-v2.png")
    # The UI bundle is licensed separately from original game media. Keep the
    # exact reviewed font files in the app resource directory so iPadOS never
    # resolves text through a host font installation.
    foreach(font IN ITEMS
        assets/fonts/NotoSans-Regular.ttf
        assets/fonts/NotoSansArabic-Regular.ttf
        assets/fonts/NotoSansDevanagari-Regular.ttf
        assets/fonts/NotoSansJP-Regular.otf
        assets/fonts/NotoSansKR-Regular.otf
        assets/fonts/NotoSansSC-Regular.otf
        assets/fonts/OFL-1.1.txt
        assets/fonts/README.md)
        set_source_files_properties("${font}" PROPERTIES
            MACOSX_PACKAGE_LOCATION "Resources/assets/fonts")
        target_sources(project-eon PRIVATE "${font}")
    endforeach()
    foreach(catalog IN ITEMS ar de el en_GB es fi fr hi it ja ko nl no pl pt_BR ru sv tr uk zh_CN)
        set_source_files_properties("po/${catalog}.po" PROPERTIES
            MACOSX_PACKAGE_LOCATION "Resources/po")
        target_sources(project-eon PRIVATE "po/${catalog}.po")
    endforeach()
endif()

# Mirror OpenCaptive's development/package layout: launcher artwork is kept
# separate from original game data and copied beside the executable.
add_custom_command(TARGET project-eon POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:project-eon>/assets/cards"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/cards"
        "$<TARGET_FILE_DIR:project-eon>/assets/cards"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/branding"
        "$<TARGET_FILE_DIR:project-eon>/assets/branding"
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts"
        "$<TARGET_FILE_DIR:project-eon>/assets/fonts"
)

# Keep catalogs beside development executables as well as in installed
# packages. This target also refreshes translations after a PO-only edit.
add_custom_target(project-eon-catalogs
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_CURRENT_SOURCE_DIR}/po"
        "$<TARGET_FILE_DIR:project-eon>/po"
    VERBATIM
)
add_dependencies(project-eon project-eon-catalogs)

if(MSVC)
    target_compile_options(project-eon PRIVATE /W4 /permissive-)
else()
    target_compile_options(project-eon PRIVATE -Wall -Wextra -Wpedantic -Wconversion)
endif()

# Embed the reviewed Project Eon mark in the native Windows executable. The
# resource is launcher artwork, not an original game asset or data container.
if(WIN32)
    target_sources(project-eon PRIVATE packaging/windows/project-eon.rc)
endif()

# GCC 15 can crash internally while compiling a small set of deliberately
# large provenance/report and parser translation units as PIE. Keep the
# workaround narrowly scoped to the observed sources; the executable remains
# PIE-hardened and the rest of the runtime retains the configured optimisation
# level. This is a compiler reliability guard, not a change to recovered game
# behaviour.
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    set_source_files_properties(
        src/main.cpp
        src/launcher.cpp
        src/data/millennium_dos_game_flow.cpp
        src/engine/deuteros_atari_bootstrap_session.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/platform/atari_st_frame.cpp
        PROPERTIES COMPILE_OPTIONS "-O1")
    # The monolithic preservation corpus test hits a distinct GCC 15 RTL
    # optimiser crash even at -O1. It is test-only code, so disable
    # optimisation for this one translation unit rather than weakening the
    # executable or recovered parsers.
    set_source_files_properties(tests/native_tests.cpp PROPERTIES COMPILE_OPTIONS "-O0")
endif()

include(CTest)
option(EON_BUILD_FUZZERS "Build Clang libFuzzer targets with sanitizers" OFF)
if(EON_BUILD_FUZZERS)
    if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
        message(FATAL_ERROR "EON_BUILD_FUZZERS requires Clang with libFuzzer")
    endif()
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_FLAGS "-fsanitize=fuzzer,address,undefined")
    check_cxx_source_compiles(
        "#include <cstddef>
         #include <cstdint>
         extern \"C\" int LLVMFuzzerTestOneInput(const std::uint8_t*, std::size_t) { return 0; }"
        EON_HAS_LIBFUZZER)
    cmake_pop_check_state()
    if(NOT EON_HAS_LIBFUZZER)
        message(FATAL_ERROR "Clang must provide the libFuzzer and sanitizer runtimes")
    endif()
    add_executable(eon-fuzz-archive-parsers
        tests/fuzz_archive_parsers.cpp
        src/data/zip_archive.cpp
        src/data/atari_st_stx.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-fuzz-archive-parsers PRIVATE src)
    target_link_libraries(eon-fuzz-archive-parsers PRIVATE ZLIB::ZLIB)
    target_compile_options(eon-fuzz-archive-parsers PRIVATE -fsanitize=fuzzer,address,undefined)
    target_link_options(eon-fuzz-archive-parsers PRIVATE -fsanitize=fuzzer,address,undefined)
    add_executable(eon-fuzz-launcher-arguments
        tests/fuzz_launcher_arguments.cpp
        src/launcher.cpp
        src/i18n.cpp
        src/platform/resource_paths.cpp
        src/platform/platform_coverage.cpp
        src/engine/release_runtime_capability.cpp
        src/engine/runtime_session.cpp
        src/data/release_manifest.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-fuzz-launcher-arguments PRIVATE src)
    target_compile_options(eon-fuzz-launcher-arguments PRIVATE -fsanitize=fuzzer,address,undefined)
    target_link_options(eon-fuzz-launcher-arguments PRIVATE -fsanitize=fuzzer,address,undefined)
endif()
if(BUILD_TESTING)
    find_package(Python3 COMPONENTS Interpreter REQUIRED)
    add_executable(eon-sha256-test tests/sha256_test.cpp src/data/sha256.cpp)
    target_include_directories(eon-sha256-test PRIVATE src)
    add_test(NAME sha256-vectors COMMAND eon-sha256-test)
    add_test(NAME launcher-resource-decode
        COMMAND project-eon --verify-launcher-resources)
    add_test(NAME launcher-resource-decode-standalone
        COMMAND project-eon --verify-launcher-resources --inspect)
    set_tests_properties(launcher-resource-decode-standalone PROPERTIES WILL_FAIL TRUE)
    add_test(NAME launcher-catalog-layout
        COMMAND ${CMAKE_COMMAND}
            "-DSOURCE_CATALOG_DIR=${CMAKE_CURRENT_SOURCE_DIR}/po"
            "-DOUTPUT_CATALOG_DIR=$<TARGET_FILE_DIR:project-eon>/po"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/verify_launcher_catalog_layout.cmake")
    add_executable(eon-launcher-text-test
        tests/launcher_text_test.cpp src/launcher_text.cpp
        src/i18n.cpp src/platform/resource_paths.cpp)
    target_include_directories(eon-launcher-text-test PRIVATE src)
    target_link_libraries(eon-launcher-text-test PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf)
    if(MSVC)
        target_compile_options(eon-launcher-text-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-launcher-text-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME launcher-text-rendering
        COMMAND eon-launcher-text-test "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts"
            "${CMAKE_CURRENT_SOURCE_DIR}/po")
    add_executable(eon-sdl-gamepad-registry-test tests/sdl_gamepad_registry_test.cpp)
    target_include_directories(eon-sdl-gamepad-registry-test PRIVATE src)
    target_link_libraries(eon-sdl-gamepad-registry-test PRIVATE SDL3::SDL3)
    add_test(NAME sdl-gamepad-registry COMMAND eon-sdl-gamepad-registry-test)
    set_tests_properties(sdl-gamepad-registry PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-primary-touch-pointer-test tests/primary_touch_pointer_test.cpp)
    target_include_directories(eon-primary-touch-pointer-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-primary-touch-pointer-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-primary-touch-pointer-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME primary-touch-pointer COMMAND eon-primary-touch-pointer-test)
    add_executable(eon-atari-st-frame-test
        tests/atari_st_frame_test.cpp src/platform/atari_st_frame.cpp)
    target_include_directories(eon-atari-st-frame-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-atari-st-frame-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-atari-st-frame-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME atari-st-colour-frame COMMAND eon-atari-st-frame-test)
    add_executable(eon-deuteros-atari-display-service-test
        tests/deuteros_atari_display_service_test.cpp)
    target_include_directories(eon-deuteros-atari-display-service-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-display-service-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-display-service-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-display-service COMMAND eon-deuteros-atari-display-service-test)
    add_executable(eon-deuteros-atari-display-return-test
        tests/deuteros_atari_display_return_test.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-display-return-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-display-return-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-display-return-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-display-return-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-display-return COMMAND eon-deuteros-atari-display-return-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-display-return PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-raster-test
        tests/deuteros_atari_intro_raster_test.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-raster-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-raster-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-raster-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-raster-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-raster COMMAND eon-deuteros-atari-intro-raster-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-raster PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-presentation-test
        tests/deuteros_atari_intro_presentation_test.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/platform/atari_st_frame.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-presentation-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-presentation-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-presentation-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-presentation-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-presentation COMMAND eon-deuteros-atari-intro-presentation-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-presentation PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-virtual-display-test
        tests/deuteros_atari_virtual_display_test.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/platform/atari_st_frame.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/deuteros_atari_stage.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-virtual-display-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-virtual-display-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-virtual-display-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-virtual-display-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-virtual-display COMMAND eon-deuteros-atari-virtual-display-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-virtual-display PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-restore-test
        tests/deuteros_atari_intro_restore_test.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/platform/atari_st_frame.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/deuteros_atari_stage.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-restore-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-restore-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-restore-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-restore-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-restore COMMAND eon-deuteros-atari-intro-restore-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-restore PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-host-session-test
        tests/deuteros_atari_intro_host_session_test.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/platform/atari_st_frame.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/deuteros_atari_stage.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-host-session-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-host-session-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-host-session-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-host-session-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-host-session COMMAND eon-deuteros-atari-intro-host-session-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-host-session PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-interrupt-trap-test
        tests/deuteros_atari_intro_interrupt_trap_test.cpp
        src/engine/deuteros_atari_display_return_service.cpp
        src/engine/deuteros_atari_intro_raster.cpp
        src/engine/deuteros_atari_intro_checksum.cpp
        src/platform/atari_st_frame.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/deuteros_atari_stage.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-interrupt-trap-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-interrupt-trap-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-interrupt-trap-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-interrupt-trap-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-interrupt-trap
        COMMAND eon-deuteros-atari-intro-interrupt-trap-test
            "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-interrupt-trap PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-interrupt-return-test
        tests/deuteros_atari_intro_interrupt_return_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-interrupt-return-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-interrupt-return-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-interrupt-return-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-interrupt-return-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-interrupt-return
        COMMAND eon-deuteros-atari-intro-interrupt-return-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-intro-interrupt-return PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-state0-service-test
        tests/deuteros_atari_state0_service_test.cpp
        src/engine/deuteros_atari_state0_service.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/deuteros_atari_stage.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-state0-service-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-state0-service-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-state0-service-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-state0-service-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-state0-service COMMAND eon-deuteros-atari-state0-service-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-state0-service PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-palette-service-test
        tests/deuteros_atari_palette_service_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-palette-service-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-palette-service-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-palette-service-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-palette-service-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-palette-service COMMAND eon-deuteros-atari-palette-service-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-palette-service PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-fourth-tick-test
        tests/deuteros_atari_fourth_tick_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-fourth-tick-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-fourth-tick-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-fourth-tick-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-fourth-tick-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-fourth-tick COMMAND eon-deuteros-atari-fourth-tick-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-fourth-tick PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-movement-test
        tests/deuteros_atari_movement_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-movement-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-movement-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-movement-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-movement-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-movement COMMAND eon-deuteros-atari-movement-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-movement PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-pass43-test
        tests/deuteros_atari_pass43_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-pass43-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-pass43-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-pass43-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-pass43-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-pass43 COMMAND eon-deuteros-atari-pass43-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-pass43 PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-pass46-test
        tests/deuteros_atari_pass46_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-pass46-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-pass46-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-pass46-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-pass46-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-pass46 COMMAND eon-deuteros-atari-pass46-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-pass46 PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-pass47-50-test
        tests/deuteros_atari_pass47_50_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-pass47-50-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-pass47-50-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-pass47-50-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-pass47-50-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-pass47-50 COMMAND eon-deuteros-atari-pass47-50-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-pass47-50 PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-scripted-frame-test
        tests/deuteros_atari_scripted_frame_test.cpp
        src/data/deuteros_atari_boot.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-scripted-frame-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-scripted-frame-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-scripted-frame-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-scripted-frame-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-scripted-frame COMMAND eon-deuteros-atari-scripted-frame-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-scripted-frame PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-wait-text-test
        tests/deuteros_atari_wait_text_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp)
    target_include_directories(eon-deuteros-atari-wait-text-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-wait-text-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-wait-text-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-wait-text-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-wait-text COMMAND eon-deuteros-atari-wait-text-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${CMAKE_CURRENT_SOURCE_DIR}/po")
    set_tests_properties(deuteros-atari-wait-text PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-wait-frame-test
        tests/deuteros_atari_wait_frame_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp)
    target_include_directories(eon-deuteros-atari-wait-frame-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-wait-frame-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-wait-frame-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-wait-frame-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-wait-frame COMMAND eon-deuteros-atari-wait-frame-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-wait-frame PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-post-wait-test
        tests/deuteros_atari_post_wait_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp
        src/platform/atari_st_frame.cpp)
    target_include_directories(eon-deuteros-atari-post-wait-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-post-wait-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-post-wait-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-post-wait-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-post-wait COMMAND eon-deuteros-atari-post-wait-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-post-wait PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-post-wait-animation-test
        tests/deuteros_atari_post_wait_animation_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp)
    target_include_directories(eon-deuteros-atari-post-wait-animation-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-post-wait-animation-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-post-wait-animation-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-post-wait-animation-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-post-wait-animation COMMAND eon-deuteros-atari-post-wait-animation-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-post-wait-animation PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-post-wait-exit-test
        tests/deuteros_atari_post_wait_exit_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-post-wait-exit-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-post-wait-exit-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-post-wait-exit-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-post-wait-exit-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-post-wait-exit COMMAND eon-deuteros-atari-post-wait-exit-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-post-wait-exit PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-state0-left-reload-test
        tests/deuteros_atari_state0_left_reload_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-state0-left-reload-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-state0-left-reload-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-state0-left-reload-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-state0-left-reload-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-state0-left-reload COMMAND eon-deuteros-atari-state0-left-reload-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-state0-left-reload PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-state2-initial-test
        tests/deuteros_atari_state2_initial_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-state2-initial-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-state2-initial-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-state2-initial-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-state2-initial-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-state2-initial COMMAND eon-deuteros-atari-state2-initial-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-state2-initial PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-state2-second-frame-test
        tests/deuteros_atari_state2_second_frame_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-state2-second-frame-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-state2-second-frame-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-state2-second-frame-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-state2-second-frame-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-state2-second-frame COMMAND eon-deuteros-atari-state2-second-frame-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-state2-second-frame PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-state2-follow-test
        tests/deuteros_atari_state2_follow_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-state2-follow-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-state2-follow-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-state2-follow-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-state2-follow-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-state2-follow COMMAND eon-deuteros-atari-state2-follow-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-state2-follow PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-selector2-test
        tests/deuteros_atari_intro_selector2_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-selector2-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-selector2-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-selector2-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-selector2-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-selector2 COMMAND eon-deuteros-atari-intro-selector2-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-intro-selector2 PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-selector2-loader-test
        tests/deuteros_atari_intro_selector2_loader_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-selector2-loader-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-selector2-loader-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-selector2-loader-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-selector2-loader-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-selector2-loader COMMAND eon-deuteros-atari-intro-selector2-loader-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-intro-selector2-loader PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-intro-start-choice-test
        tests/deuteros_atari_intro_start_choice_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-intro-start-choice-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-intro-start-choice-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-intro-start-choice-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-intro-start-choice-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-intro-start-choice COMMAND eon-deuteros-atari-intro-start-choice-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-intro-start-choice PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-start-menu-overlay-test
        tests/deuteros_atari_start_menu_overlay_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-start-menu-overlay-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-start-menu-overlay-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-start-menu-overlay-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-start-menu-overlay-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-start-menu-overlay COMMAND eon-deuteros-atari-start-menu-overlay-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-start-menu-overlay PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-start-menu-session-test
        tests/deuteros_atari_start_menu_session_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-start-menu-session-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-start-menu-session-test PRIVATE SDL3::SDL3 ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-start-menu-session-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-start-menu-session-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-start-menu-session COMMAND eon-deuteros-atari-start-menu-session-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-start-menu-session PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-post-wait-menu-test
        tests/deuteros_atari_post_wait_menu_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-post-wait-menu-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-post-wait-menu-test PRIVATE SDL3::SDL3 ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-post-wait-menu-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-post-wait-menu-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-post-wait-menu COMMAND eon-deuteros-atari-post-wait-menu-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-post-wait-menu PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-game-ram-vbl-test
        tests/deuteros_atari_game_ram_vbl_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-game-ram-vbl-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-game-ram-vbl-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-game-ram-vbl-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-game-ram-vbl-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-game-ram-vbl COMMAND eon-deuteros-atari-game-ram-vbl-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-game-ram-vbl PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-vbl-timer-score-test
        tests/deuteros_atari_vbl_timer_score_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-vbl-timer-score-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-vbl-timer-score-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-vbl-timer-score-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-vbl-timer-score-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-vbl-timer-score COMMAND eon-deuteros-atari-vbl-timer-score-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-vbl-timer-score PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-vbl-cursor-erase-test
        tests/deuteros_atari_vbl_cursor_erase_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-vbl-cursor-erase-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-vbl-cursor-erase-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-vbl-cursor-erase-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-vbl-cursor-erase-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-vbl-cursor-erase COMMAND eon-deuteros-atari-vbl-cursor-erase-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-vbl-cursor-erase PROPERTIES SKIP_RETURN_CODE 77)
    foreach(text_kind IN ITEMS glyph commands)
        set(text_target "eon-deuteros-atari-startup-text-${text_kind}-test")
        add_executable("${text_target}"
            "tests/deuteros_atari_startup_text_${text_kind}_test.cpp"
            src/data/sha256.cpp)
        target_include_directories("${text_target}" PRIVATE src)
        add_test(NAME "deuteros-atari-startup-text-${text_kind}"
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_deuteros_atari_startup_text.py"
                "$<TARGET_FILE:${text_target}>"
                "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
                "${text_kind}")
        set_tests_properties("deuteros-atari-startup-text-${text_kind}" PROPERTIES SKIP_RETURN_CODE 77)
    endforeach()
    add_executable(eon-deuteros-atari-startup-first-text-test
        tests/deuteros_atari_startup_first_text_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-startup-first-text-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-startup-first-text-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-startup-first-text-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-startup-first-text-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-startup-first-text
        COMMAND eon-deuteros-atari-startup-first-text-test
            "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
            "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 2 of 2).zip")
    set_tests_properties(deuteros-atari-startup-first-text PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-startup-ikbd-poll-test
        tests/deuteros_atari_startup_ikbd_poll_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-startup-ikbd-poll-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-startup-ikbd-poll-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-startup-ikbd-poll-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-startup-ikbd-poll-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-startup-ikbd-poll COMMAND eon-deuteros-atari-startup-ikbd-poll-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-startup-ikbd-poll PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-psg-control-test
        tests/deuteros_atari_psg_control_test.cpp
        src/data/deuteros_atari_boot.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
    target_include_directories(eon-deuteros-atari-psg-control-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-psg-control-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-psg-control-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-psg-control-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-psg-control COMMAND eon-deuteros-atari-psg-control-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip")
    set_tests_properties(deuteros-atari-psg-control PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-atari-wait-overlay-test
        tests/deuteros_atari_wait_overlay_test.cpp
        src/game_text_localization.cpp src/i18n.cpp src/launcher_text.cpp
        src/platform/resource_paths.cpp src/data/sha256.cpp src/data/zip_archive.cpp)
    target_include_directories(eon-deuteros-atari-wait-overlay-test PRIVATE src)
    target_link_libraries(eon-deuteros-atari-wait-overlay-test PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-atari-wait-overlay-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-atari-wait-overlay-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-atari-wait-overlay COMMAND eon-deuteros-atari-wait-overlay-test
        "${EON_DIRECT_DATA_DIR}/Deuteros (1991)(Activision)(M3)(Disk 1 of 2)[cr Replicants].zip"
        "${CMAKE_CURRENT_SOURCE_DIR}/po" "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    set_tests_properties(deuteros-atari-wait-overlay PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-millennium-atari-disk-prompt-overlay-test
        tests/millennium_atari_disk_prompt_overlay_test.cpp
        src/game_text_localization.cpp src/i18n.cpp src/launcher_text.cpp
        src/platform/resource_paths.cpp src/data/sha256.cpp src/data/zip_archive.cpp src/data/fat12.cpp)
    target_include_directories(eon-millennium-atari-disk-prompt-overlay-test PRIVATE src)
    target_link_libraries(eon-millennium-atari-disk-prompt-overlay-test PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-millennium-atari-disk-prompt-overlay-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-atari-disk-prompt-overlay-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-atari-disk-prompt-overlay COMMAND eon-millennium-atari-disk-prompt-overlay-test
        "${EON_DIRECT_DATA_DIR}/Millenium 2.2 (1989)(Electric Dreams)[cr Equinox][one disk].zip"
        "${CMAKE_CURRENT_SOURCE_DIR}/po" "${CMAKE_CURRENT_SOURCE_DIR}/assets/fonts")
    set_tests_properties(millennium-atari-disk-prompt-overlay PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-millennium-atari-post-config-read-test
        tests/millennium_atari_post_config_read_test.cpp
        src/engine/native_runtime_memory.cpp src/data/sha256.cpp src/data/zip_archive.cpp src/data/fat12.cpp)
    target_include_directories(eon-millennium-atari-post-config-read-test PRIVATE src)
    target_link_libraries(eon-millennium-atari-post-config-read-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-millennium-atari-post-config-read-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-atari-post-config-read-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-atari-post-config-read COMMAND eon-millennium-atari-post-config-read-test
        "${EON_DIRECT_DATA_DIR}/Millenium 2.2 (1989)(Electric Dreams)[cr Equinox][one disk].zip")
    set_tests_properties(millennium-atari-post-config-read PROPERTIES SKIP_RETURN_CODE 77)
    # An externally retained checkpoint can join a developer's CTest run only
    # through an explicit absolute directory. It remains opaque to the native
    # tests and is never copied into the build tree or a package.
    set(EON_REPLAY_FIXTURE_DIR "" CACHE PATH
        "Absolute external Project Eon replay-fixture directory to verify with CTest")
    set(EON_REPLAY_CAPTURE_DIR "" CACHE PATH
        "Absolute external capture-receipt directory bound to the replay fixture")
    set(EON_REPLAY_CAPTURE_KIND "" CACHE STRING
        "Capture kind used to validate the replay fixture receipt")
    # This corpus test deliberately requires every in-scope archive-layout
    # release. The Spanish Millennium DOS archive remains optional
    # preservation media; installed direct data is a distinct input shape.
    set(EON_REAL_DATA_DIR "" CACHE PATH
        "Absolute original-media root containing the complete five-release in-scope archive corpus")
    set(EON_DIRECT_DATA_DIR "" CACHE PATH
        "Absolute original-media root containing recognised installed direct media")
    set(EON_CONTAINER_DATA_DIR "" CACHE PATH
        "Absolute original-media root containing recognised split-container disk sets")
    if(EON_CONTAINER_DATA_DIR)
        add_executable(eon-container-media-tests
            tests/container_media_tests.cpp
            src/platform/game_data.cpp
            src/data/release_manifest.cpp
            src/data/zip_archive.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-container-media-tests PRIVATE src)
        target_link_libraries(eon-container-media-tests PRIVATE ZLIB::ZLIB)
        add_test(NAME container-media-admission
            COMMAND eon-container-media-tests "${EON_CONTAINER_DATA_DIR}")
    endif()
    add_executable(eon-sdl-native-viewport-test
        tests/sdl_native_viewport_test.cpp src/display_geometry.cpp)
    target_include_directories(eon-sdl-native-viewport-test PRIVATE src)
    target_link_libraries(eon-sdl-native-viewport-test PRIVATE SDL3::SDL3)
    if(MSVC)
        target_compile_options(eon-sdl-native-viewport-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-sdl-native-viewport-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME sdl-native-viewport COMMAND eon-sdl-native-viewport-test)
    add_executable(eon-millennium-input-latch-test tests/millennium_input_latch_test.cpp)
    target_include_directories(eon-millennium-input-latch-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-input-latch-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-input-latch-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-input-latch COMMAND eon-millennium-input-latch-test)
    add_executable(eon-deuteros-gameplay-input-latch-test tests/deuteros_gameplay_input_latch_test.cpp)
    target_include_directories(eon-deuteros-gameplay-input-latch-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-gameplay-input-latch-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-gameplay-input-latch-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-gameplay-input-latch COMMAND eon-deuteros-gameplay-input-latch-test)
    add_executable(eon-native-tests
        tests/native_tests.cpp
        src/data/m68k_executor.cpp
        tests/deuteros_amiga_exec_runtime_test.cpp
        tests/deuteros_atari_intro_runtime_host_test.cpp
        tests/deuteros_amiga_research_project_completion_test.hpp
        tests/deuteros_amiga_research_project_skill_test.hpp
        tests/deuteros_amiga_research_project_special_test.hpp
        tests/deuteros_amiga_research_special_service_prefix_test.hpp
        tests/deuteros_amiga_research_special_panel_test.hpp
        tests/deuteros_amiga_research_special_palette_test.hpp
        tests/deuteros_amiga_research_special_selector_test.hpp
        tests/deuteros_amiga_research_special_descriptor_test.hpp
        tests/deuteros_amiga_research_special_copy_loop_test.hpp
        tests/deuteros_amiga_research_special_post_copy_test.hpp
        tests/deuteros_amiga_research_special_return_test.hpp
        tests/deuteros_amiga_research_special_resume_test.hpp
        tests/deuteros_amiga_research_disk_identity_test.hpp
        tests/millennium_dos_title_runtime_test.cpp
        tests/millennium_dos_post_gx_mode_check_test.cpp
        tests/millennium_dos_post_gx_video_setup_test.cpp
        tests/millennium_dos_post_gx_palette_test.cpp
        tests/millennium_dos_post_gx_palette_return_test.cpp
        tests/millennium_dos_post_gx_buffer_setup_test.cpp
        tests/millennium_dos_post_gx_buffer_return_test.cpp
        tests/millennium_dos_post_gx_index_setup_test.cpp
        tests/millennium_dos_post_gx_ega_return_test.cpp
        tests/millennium_dos_base_probe_sprite_entry_test.cpp
        tests/millennium_dos_resource_assignment_status_test.cpp
        tests/millennium_dos_resource_status_prefix_test.cpp
        tests/millennium_dos_selector_three_animation_test.cpp
        tests/millennium_dos_selector_three_clock_test.cpp
        tests/millennium_dos_research_resource_debit_test.cpp
        tests/millennium_dos_research_debit_animation_test.cpp
        tests/millennium_dos_research_debit_label_test.cpp
        tests/millennium_dos_secondary_special_branch_test.cpp
        tests/millennium_dos_secondary_special_dialog_test.cpp
        tests/millennium_dos_secondary_special_glyph_test.cpp
        tests/millennium_dos_secondary_special_rectangle_test.cpp
        tests/millennium_dos_secondary_special_mcga_test.cpp
        tests/millennium_dos_secondary_transition_test.cpp
        tests/millennium_dos_secondary_assignment_test.cpp
        tests/millennium_dos_secondary_assignment_empty_status_test.cpp
        tests/millennium_dos_secondary_assignment_numeric_test.cpp
        tests/millennium_dos_post_gx_changed_dispatch_test.cpp
        tests/millennium_dos_post_gx_changed_video_return_test.cpp
        tests/millennium_dos_post_gx_final_video_return_test.cpp
        tests/millennium_dos_post_gx_local_return_test.cpp
        tests/millennium_dos_post_gx_table_call_test.cpp
        tests/millennium_dos_f4_list_prefix_test.cpp
        tests/millennium_dos_f4_right_cancel_test.cpp
        tests/millennium_dos_f4_keyboard_poll_test.cpp
        tests/millennium_dos_f4_selected_wait_test.cpp
        tests/millennium_dos_f4_selected_text_plan_test.cpp
        tests/millennium_dos_f5_bulletin_prefix_test.cpp
        tests/millennium_dos_f5_bulletin_initialization_test.cpp
        tests/millennium_dos_f5_inner_rectangle_test.cpp
        tests/millennium_dos_f5_inner_text_test.cpp
        tests/millennium_dos_busy_bulletin_test.cpp
        tests/millennium_dos_bulletin_record_draw_test.cpp
        tests/millennium_dos_analysis_short_test.cpp
        tests/millennium_dos_research_diagram_test.cpp
        tests/millennium_dos_research_panel_text_test.cpp
        tests/millennium_dos_file_panel_list_render_test.cpp
        tests/millennium_dos_research_panel_coordinator_test.cpp
        tests/millennium_dos_research_panel_host_test.cpp
        tests/millennium_dos_research_panel_outline_test.cpp
        tests/millennium_dos_research_resource_check_test.cpp
        tests/millennium_dos_research_projects_test.cpp
        tests/millennium_dos_research_completion_test.cpp
        tests/millennium_dos_research_production_chain_test.cpp
        tests/millennium_dos_base_occupied_gx_test.cpp
        tests/millennium_dos_base_occupied_aligned_test.cpp
        tests/millennium_dos_research_secondary_clock_test.cpp
        tests/millennium_dos_research_secondary_start_test.cpp
        tests/millennium_dos_research_secondary_rectangle_test.cpp
        tests/millennium_dos_research_secondary_geometry_test.cpp
        tests/millennium_dos_research_secondary_draw_test.cpp
        tests/millennium_dos_research_secondary_mcga_draw_test.cpp
        tests/millennium_dos_secondary_mcga_stream_test.cpp
        tests/millennium_dos_secondary_list_text_test.cpp
        tests/millennium_dos_research_secondary_hide_test.cpp
        tests/millennium_dos_research_secondary_cursor_hide_test.cpp
        tests/millennium_dos_research_secondary_live_dispatch_test.cpp
        tests/millennium_dos_research_secondary_restore_test.cpp
        tests/millennium_dos_research_list_test.cpp
        tests/millennium_dos_research_keyboard_test.cpp
        tests/millennium_dos_research_screen_test.cpp
        tests/millennium_dos_research_object_entry_test.cpp
        tests/millennium_dos_research_object_map_select_test.cpp
        tests/millennium_dos_research_object_map_draw_test.cpp
        tests/millennium_dos_energy_plan_test.cpp
        tests/millennium_dos_energy_calculation_test.cpp
        tests/millennium_dos_energy_text_plan_test.cpp
        tests/millennium_dos_energy_numbers_test.cpp
        tests/millennium_dos_planet_info_test.cpp
        tests/millennium_dos_planet_info_plan_test.cpp
        tests/millennium_dos_planet_first_number_test.cpp
        tests/millennium_dos_planet_indexed_text_test.cpp
        tests/millennium_dos_planet_failsafe_test.cpp
        tests/millennium_dos_planet_decimal_test.cpp
        tests/millennium_dos_planet_after_decimal_test.cpp
        tests/millennium_dos_planet_sound_return_test.cpp
        tests/millennium_dos_resource_panel_plan_test.cpp
        tests/millennium_dos_resource_status_test.cpp
        tests/millennium_dos_resource_warning_test.cpp
        tests/millennium_dos_energy_return_test.cpp
        tests/millennium_dos_energy_map_resume_test.cpp
        tests/millennium_dos_energy_map_wait_test.cpp
        tests/millennium_dos_energy_status_selector_test.cpp
        tests/millennium_dos_energy_map_poll_test.cpp
        tests/millennium_dos_energy_sound_return_test.cpp
        tests/millennium_dos_energy_gx_test.cpp
        tests/millennium_dos_f5_bulletin_panel_test.cpp
        tests/millennium_dos_f4_list_drawing_test.cpp
        tests/millennium_dos_f4_ega_screen_save_test.cpp
        tests/millennium_dos_f4_ega_rectangle_test.cpp
        tests/millennium_dos_post_gx_record_load_test.cpp
        tests/millennium_dos_sdl_framebuffer_test.cpp
        ${EON_RUNTIME_SOURCES}
    )
    add_executable(eon-millennium-gx-type-two-test
        tests/millennium_dos_gx_type_two_decode_test.cpp
        src/engine/millennium_dos_gx_type_two_decode.cpp
        src/data/sha256.cpp)
    add_executable(eon-millennium-gx-record-render-test
        tests/millennium_dos_post_gx_record_render_main.cpp
        tests/millennium_dos_post_gx_record_load_test.cpp
        src/engine/millennium_dos_post_gx_record_load_eon.cpp
        src/engine/millennium_dos_post_gx_record_render_eon.cpp
        src/engine/millennium_dos_post_gx_caller_preparation_eon.cpp
        src/engine/millennium_dos_gx_type_two_decode.cpp
        src/engine/millennium_dos_gx_mode4_planar.cpp
        src/engine/native_runtime_memory.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-millennium-gx-record-render-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-gx-record-render-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-gx-record-render-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-gx-record-render-admission COMMAND eon-millennium-gx-record-render-test)
    target_include_directories(eon-millennium-gx-type-two-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-gx-type-two-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-gx-type-two-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-gx-type-two COMMAND eon-millennium-gx-type-two-test)
    if(EON_DIRECT_DATA_DIR AND EXISTS "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/GX.LIB")
        add_test(NAME millennium-gx-type-two-media COMMAND eon-millennium-gx-type-two-test
            "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/GX.LIB")
    endif()
    add_executable(eon-millennium-int15-eon-policy-test
        tests/millennium_dos_title_int15_eon_no_cassette_test.cpp
        src/engine/millennium_dos_title_int15_eon_no_cassette_service.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-millennium-int15-eon-policy-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-int15-eon-policy-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-int15-eon-policy-test PRIVATE -UNDEBUG)
    endif()
    add_executable(eon-millennium-dos-title-timer-eon-compatibility-test
        tests/millennium_dos_title_timer_eon_compatibility_test.cpp
        src/engine/millennium_dos_title_timer_eon_compatibility_service.cpp
        src/engine/native_runtime_memory.cpp
        src/engine/bounded_memory_transfer.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-millennium-dos-title-timer-eon-compatibility-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-dos-title-timer-eon-compatibility-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-dos-title-timer-eon-compatibility-test PRIVATE -UNDEBUG)
    endif()
    add_executable(eon-millennium-dos-pc-speaker-test
        tests/millennium_dos_pc_speaker_test.cpp
        src/engine/millennium_dos_pc_speaker.cpp)
    target_include_directories(eon-millennium-dos-pc-speaker-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-dos-pc-speaker-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-dos-pc-speaker-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-dos-pc-speaker COMMAND eon-millennium-dos-pc-speaker-test)
    if(EON_DIRECT_DATA_DIR AND EXISTS
        "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/TITLES.EXE")
        add_test(NAME millennium-dos-title-timer-eon-compatibility
            COMMAND eon-millennium-dos-title-timer-eon-compatibility-test
                "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/TITLES.EXE")
    else()
        add_test(NAME millennium-dos-title-timer-eon-compatibility
            COMMAND eon-millennium-dos-title-timer-eon-compatibility-test "")
        set_tests_properties(millennium-dos-title-timer-eon-compatibility PROPERTIES
            SKIP_RETURN_CODE 77)
    endif()
    if(EON_DIRECT_DATA_DIR AND EXISTS
        "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/TITLES.EXE")
        add_test(NAME millennium-int15-eon-no-cassette-direct-media
            COMMAND eon-millennium-int15-eon-policy-test
                "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2/TITLES.EXE")
    endif()
    target_include_directories(eon-native-tests PRIVATE src)
    target_link_libraries(eon-native-tests PRIVATE SDL3::SDL3 SDL3_ttf::SDL3_ttf ZLIB::ZLIB)
    target_compile_definitions(eon-native-tests PRIVATE
        EON_LOCALE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/po"
        EON_REAL_DATA_DIR="${EON_REAL_DATA_DIR}"
    )
    # Native tests deliberately use assert() for their byte-exact preservation
    # contracts. Keep those assertions enabled even when the application is
    # built as Release, where CMake otherwise defines NDEBUG globally.
    if(MSVC)
        target_compile_options(eon-native-tests PRIVATE /UNDEBUG)
        # The byte-exact corpus test intentionally keeps many independent
        # release/session fixtures alive in one main() so later assertions can
        # prove revocation and cross-release isolation. MSVC's default 1 MiB
        # executable stack is smaller than that test-only fixture frame and
        # terminates before the first assertion with STATUS_STACK_OVERFLOW.
        # This changes only the non-installed test executable; the runtime
        # keeps the platform default stack contract.
        target_link_options(eon-native-tests PRIVATE /STACK:8388608)
    else()
        target_compile_options(eon-native-tests PRIVATE -UNDEBUG)
        # GCC 15 on aarch64 can ICE during RTL expansion for the deliberately
        # large native preservation test translation unit when PIE codegen is
        # enabled. The installed runtime remains PIE-hardened; this applies
        # only to the local, non-distributed test executable.
        if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
            target_compile_options(eon-native-tests PRIVATE -fno-pie)
            target_link_options(eon-native-tests PRIVATE -no-pie)
        endif()
    endif()
    # Native fixtures never use the system temporary directory. This protects
    # constrained preservation workstations and keeps test artefacts outside
    # both the checkout and user-supplied game media.
    # Test scratch remains outside the checkout and all original-media roots.
    # Callers may provide an explicit external path; otherwise select the
    # platform's user cache rather than a CMake build directory or /tmp.
    if(DEFINED ENV{EON_TEST_TMPDIR} AND NOT "$ENV{EON_TEST_TMPDIR}" STREQUAL "")
        set(EON_TEST_TMPDIR "$ENV{EON_TEST_TMPDIR}")
    elseif(WIN32 AND DEFINED ENV{LOCALAPPDATA} AND NOT "$ENV{LOCALAPPDATA}" STREQUAL "")
        set(EON_TEST_TMPDIR "$ENV{LOCALAPPDATA}/ProjectEon/tests")
    elseif(DEFINED ENV{HOME} AND NOT "$ENV{HOME}" STREQUAL "")
        set(EON_TEST_TMPDIR "$ENV{HOME}/.cache/project-eon-tools/tests")
    else()
        message(FATAL_ERROR "Set EON_TEST_TMPDIR to an external test scratch directory")
    endif()
    file(MAKE_DIRECTORY "${EON_TEST_TMPDIR}")
    add_test(NAME native-data-detection COMMAND eon-native-tests)
    add_test(NAME millennium-dos-sdl-framebuffer
        COMMAND eon-native-tests --millennium-dos-sdl-framebuffer)
    set_tests_properties(native-data-detection PROPERTIES
        ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
    if(EON_DIRECT_DATA_DIR)
        add_test(NAME deuteros-atari-intro-runtime-host
            COMMAND eon-native-tests --deuteros-atari-intro-runtime-host "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-atari-intro-runtime-host PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}" SKIP_RETURN_CODE 77)
        add_test(NAME deuteros-amiga-title-hit-selection-real-media
            COMMAND eon-native-tests --deuteros-amiga-title-hit-selection
                "${EON_DIRECT_DATA_DIR}")
    endif()
    add_executable(eon-deuteros-amiga-sprite-control-test
        tests/deuteros_amiga_sprite_control_test.cpp)
    target_include_directories(eon-deuteros-amiga-sprite-control-test PRIVATE src)
    add_test(NAME deuteros-amiga-sprite-control
        COMMAND eon-deuteros-amiga-sprite-control-test)
    add_executable(eon-deuteros-amiga-exec-compatibility-test
        tests/deuteros_amiga_exec_compatibility_test.cpp
        src/engine/deuteros_amiga_exec_compatibility_service.cpp)
    target_include_directories(eon-deuteros-amiga-exec-compatibility-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-exec-compatibility-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-exec-compatibility-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-exec-compatibility
        COMMAND eon-deuteros-amiga-exec-compatibility-test)
    add_executable(eon-deuteros-amiga-input-device-eon-compatibility-test
        tests/deuteros_amiga_input_device_eon_compatibility_test.cpp
        src/engine/deuteros_amiga_input_device_eon_compatibility_service.cpp)
    target_include_directories(eon-deuteros-amiga-input-device-eon-compatibility-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-input-device-eon-compatibility-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-input-device-eon-compatibility-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-input-device-eon-compatibility
        COMMAND eon-deuteros-amiga-input-device-eon-compatibility-test)
    add_executable(eon-deuteros-amiga-trackdisk-eon-compatibility-test
        tests/deuteros_amiga_trackdisk_eon_compatibility_test.cpp
        src/engine/deuteros_amiga_trackdisk_eon_compatibility_service.cpp
        src/data/deuteros_amiga_data_disk.cpp
        src/data/amiga_adf.cpp
        src/data/zip_archive.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-deuteros-amiga-trackdisk-eon-compatibility-test PRIVATE src)
    target_link_libraries(eon-deuteros-amiga-trackdisk-eon-compatibility-test PRIVATE ZLIB::ZLIB)
    target_compile_definitions(eon-deuteros-amiga-trackdisk-eon-compatibility-test PRIVATE
        EON_DIRECT_DATA_DIR="${EON_DIRECT_DATA_DIR}")
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-trackdisk-eon-compatibility-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-trackdisk-eon-compatibility-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-trackdisk-eon-compatibility
        COMMAND eon-deuteros-amiga-trackdisk-eon-compatibility-test)
    set_tests_properties(deuteros-amiga-trackdisk-eon-compatibility PROPERTIES SKIP_RETURN_CODE 77)
    add_executable(eon-deuteros-amiga-response-queue-eon-compatibility-test
        tests/deuteros_amiga_response_queue_eon_compatibility_test.cpp
        src/data/deuteros_amiga_title_zero_response_loop.cpp
        src/data/sha256.cpp
        src/engine/deuteros_amiga_response_queue_eon_compatibility_service.cpp
        src/engine/deuteros_amiga_graphics_eon_compatibility_service.cpp
        src/engine/bounded_memory_transfer.cpp
        src/engine/deuteros_amiga_title_planar_patch.cpp
        src/engine/native_runtime_memory.cpp)
    target_include_directories(eon-deuteros-amiga-response-queue-eon-compatibility-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-response-queue-eon-compatibility-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-response-queue-eon-compatibility-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-response-queue-eon-compatibility
        COMMAND eon-deuteros-amiga-response-queue-eon-compatibility-test)
    if(EON_DIRECT_DATA_DIR)
        add_test(NAME deuteros-research-special-return
            COMMAND eon-native-tests --deuteros-research-special-return
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-return PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-post-copy
            COMMAND eon-native-tests --deuteros-research-special-post-copy
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-post-copy PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-copy-loop
            COMMAND eon-native-tests --deuteros-research-special-copy-loop
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-copy-loop PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-descriptor
            COMMAND eon-native-tests --deuteros-research-special-descriptor
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-descriptor PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-selector
            COMMAND eon-native-tests --deuteros-research-special-selector
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-selector PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-palette
            COMMAND eon-native-tests --deuteros-research-special-palette
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-palette PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-panel
            COMMAND eon-native-tests --deuteros-research-special-panel
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-panel PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-special-service-prefix
            COMMAND eon-native-tests --deuteros-research-special-service-prefix
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-special-service-prefix PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-project-special
            COMMAND eon-native-tests --deuteros-research-project-special
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-project-special PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-project-skill
            COMMAND eon-native-tests --deuteros-research-project-skill
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-project-skill PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-research-project-completion
            COMMAND eon-native-tests --deuteros-research-project-completion
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-research-project-completion PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-amiga-native-exec-compatibility
            COMMAND eon-native-tests --deuteros-amiga-exec-runtime
                "${EON_DIRECT_DATA_DIR}")
        add_test(NAME deuteros-amiga-continuous-real-media
            COMMAND eon-native-tests --deuteros-amiga-continuous "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-continuous-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-shuttle-view-labels-real-media
            COMMAND eon-native-tests --deuteros-amiga-shuttle-view-labels
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-shuttle-view-labels-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-amiga-earth-zoom-pixels-real-media
            COMMAND eon-native-tests --deuteros-amiga-earth-zoom-pixels
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-earth-zoom-pixels-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 120)
        add_test(NAME deuteros-amiga-french-earth-city-real-media
            COMMAND eon-native-tests --deuteros-amiga-french-earth-city "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-french-earth-city-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-french-time-return-real-media
            COMMAND eon-native-tests --deuteros-amiga-french-time-return "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-french-time-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-french-research-real-media
            COMMAND eon-native-tests --deuteros-amiga-french-research "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-french-research-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        set_tests_properties(deuteros-amiga-native-exec-compatibility PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-research-reentry-real-media
            COMMAND eon-native-tests --deuteros-amiga-research-reentry
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-research-reentry-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-earth-shuttle-action-real-media
            COMMAND eon-native-tests --deuteros-amiga-research-reentry
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-earth-shuttle-action-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EARTH_SHUTTLE_ACTION=1"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-earth-shuttle-display-real-media
            COMMAND eon-native-tests --deuteros-amiga-research-reentry
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-earth-shuttle-display-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EARTH_SHUTTLE_ACTION=1;EON_TEST_EARTH_SHUTTLE_DISPLAY=1"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-shuttle-reentry-click-real-media
            COMMAND eon-native-tests --deuteros-amiga-research-reentry
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-shuttle-reentry-click-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EARTH_SHUTTLE_ACTION=1;EON_TEST_EARTH_SHUTTLE_DISPLAY=1;EON_TEST_EARTH_SHUTTLE_REENTRY_CLICK=1"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-production-order-real-media
            COMMAND eon-native-tests --deuteros-amiga-production-order
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-production-order-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 1200)
        add_test(NAME deuteros-amiga-production-interrupt-real-media
            COMMAND eon-native-tests --deuteros-amiga-production-interrupt
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-production-interrupt-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 360)
        add_test(NAME deuteros-amiga-second-queue-real-media
            COMMAND eon-native-tests --deuteros-amiga-second-queue
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-second-queue-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 360)
        add_test(NAME deuteros-amiga-worker-scenario-real-media
            COMMAND eon-native-tests --deuteros-amiga-worker-scenario
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-worker-scenario-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 180)
        add_test(NAME deuteros-amiga-title-selector-branch-targets-real-media
            COMMAND eon-native-tests --deuteros-title-stage-selector-branches
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-title-selector-branch-targets-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 180)
        add_test(NAME deuteros-amiga-title-initializer-eon-prefix-real-media
            COMMAND eon-native-tests --deuteros-title-initializer-eon-prefix
                "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(deuteros-amiga-title-initializer-eon-prefix-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            SKIP_RETURN_CODE 77
            TIMEOUT 180)
        add_executable(eon-millennium-dos-video-driver-profile-test
            tests/millennium_dos_video_driver_profile_test.cpp
            src/engine/millennium_dos_int93_text_session.cpp
            src/data/millennium_dos_text_driver.cpp
            src/engine/millennium_dos_video_function_zero_session.cpp
            src/engine/millennium_dos_video_function_zero_eon_compatibility.cpp
            src/engine/millennium_dos_video_function_four_eon_compatibility.cpp
            src/engine/millennium_dos_virtual_vga_eon_palette.cpp
            src/engine/millennium_dos_title_memory_eon_compatibility.cpp
            src/engine/millennium_dos_title_file_eon_compatibility.cpp
            src/engine/millennium_dos_title_library_read_eon_compatibility.cpp
            src/engine/millennium_dos_virtual_vga_eon_palette_block.cpp
            src/engine/millennium_dos_title_dos_vector_zero_eon_compatibility.cpp
            src/engine/millennium_dos_title_virtual_dos_vector_policy_eon.cpp
            src/engine/native_runtime_memory.cpp
            src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
            src/engine/millennium_dos_compatibility_runner.cpp
            src/engine/millennium_dos_paragraph_arena.cpp
            src/engine/millennium_dos_title_child_compatibility_service.cpp
            src/engine/millennium_dos_video_function_six_clip_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_session.cpp
            src/engine/millennium_dos_video_function_six_ega_register_select_session.cpp
            src/engine/millennium_dos_video_function_six_ega_prepare_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_call_session.cpp
            src/engine/millennium_dos_video_function_six_ega_lookup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_alignment_session.cpp
            src/engine/millennium_dos_video_function_six_ega_setup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_plane_copy_session.cpp
            src/engine/millennium_dos_ega_latch_xchg.cpp
            src/engine/millennium_dos_ega_unaligned_copy_session.cpp
            src/engine/millennium_dos_ega_unaligned_entry_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_table_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_pointer_setup_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_register_setup_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
            src/engine/millennium_dos_video_function_31_session.cpp
            src/engine/millennium_dos_video_function_13_session.cpp
            src/engine/millennium_dos_video_function_13_interrupt_session.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-driver-profile-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-driver-profile-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-driver-profile-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-driver-profiles-real-media
            COMMAND eon-millennium-dos-video-driver-profile-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-int93-text-session-test
            tests/millennium_dos_int93_text_session_test.cpp
            src/engine/millennium_dos_int93_text_session.cpp
            src/data/millennium_dos_text_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-int93-text-session-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-int93-text-session-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-int93-text-session-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-int93-text-session-real-media
            COMMAND eon-millennium-dos-int93-text-session-test "${EON_DIRECT_DATA_DIR}")
        add_test(NAME millennium-dos-title-runtime-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        add_test(NAME millennium-dos-post-gx-ega-return-real-media
            COMMAND eon-native-tests --post-gx-ega-return "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-title-runtime-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FULL_TITLE_LOOP=1")
        add_test(NAME millennium-dos-mcga-map-live-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-map-live-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_MAP_LIVE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-moon-dac-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-moon-dac-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_MOON_DAC=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-research-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-research-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-retrace-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-retrace-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_RETRACE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-screen-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-screen-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SCREEN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-list-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-list-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_LIST=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-selection-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-selection-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-queue-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-queue-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-queue-selection-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-queue-selection-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-queue-icon-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-queue-icon-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-queue-conversion-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-queue-conversion-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-map-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-map-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-map-annotation-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-map-annotation-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-home-order-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-home-order-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_HOME_LIVE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-probe-arrival-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-probe-arrival-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_HOME_LIVE=1;EON_TEST_MCGA_PROBE_ARRIVAL=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-target-order-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-target-order-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_TARGET_PREVIEW=1;EON_TEST_MCGA_TARGET_ORDER_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-target-arrival-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-target-arrival-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_TARGET_PREVIEW=1;EON_TEST_MCGA_TARGET_ORDER_RETURN=1;EON_TEST_MCGA_TARGET_ARRIVAL=1;EON_TEST_MCGA_TARGET_CONTINUE=1"
            TIMEOUT 1800)
        add_test(NAME millennium-dos-mcga-target-arrival-colony-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-target-arrival-colony-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_TARGET_PREVIEW=1;EON_TEST_MCGA_TARGET_ORDER_RETURN=1;EON_TEST_MCGA_TARGET_ARRIVAL=1;EON_TEST_MCGA_TARGET_ARRIVAL_COLONY=1"
            TIMEOUT 1800)
        add_test(NAME millennium-dos-mcga-target-cancel-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-target-cancel-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1;EON_TEST_MCGA_QUEUE_MAP_ANNOTATION=1;EON_TEST_MCGA_TARGET_PREVIEW=1;EON_TEST_MCGA_TARGET_CANCEL=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-command-map-icons-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-command-map-icons-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_QUEUE=1;EON_TEST_MCGA_QUEUE_PREVIEW=1;EON_TEST_MCGA_QUEUE_SELECTION=1;EON_TEST_MCGA_QUEUE_ICON=1;EON_TEST_MCGA_QUEUE_CONVERT=1;EON_TEST_MCGA_QUEUE_MAP_RETURN=1;EON_TEST_MCGA_QUEUE_MAP_ICONS=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-restore-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-restore-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_FILE_PANEL_RESTORE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-file-panel-yes-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-file-panel-yes-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_FILE_PANEL_SELECTION=1;EON_TEST_MCGA_FILE_PANEL_RESTORE=1;EON_TEST_MCGA_FILE_PANEL_YES=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-industry-panel-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-industry-panel-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_INDUSTRY_PANEL=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-colony-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-colony-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_COLONY=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-research-completion-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-research-completion-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-kind-five-research-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-kind-five-research-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_KIND_FIVE_RESEARCH=1;EON_TEST_MCGA_POST_RESEARCH_TIME=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-secondary-list-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-secondary-list-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_KIND_FIVE_RESEARCH=1;EON_TEST_MCGA_SECONDARY_LIST=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-research-repeat-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-research-repeat-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_REPEAT_RESEARCH=1;EON_TEST_MCGA_POST_RESEARCH_TIME=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-production-empty-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-production-empty-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_REPEAT_RESEARCH=1;EON_TEST_MCGA_PRODUCTION_PREFIX=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-completed-list-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-completed-list-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_REPEAT_RESEARCH=1;EON_TEST_MCGA_PRODUCTION_PREFIX=1;EON_TEST_MCGA_COMPLETED_LIST=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-completed-selection-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-completed-selection-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_REPEAT_RESEARCH=1;EON_TEST_MCGA_PRODUCTION_PREFIX=1;EON_TEST_MCGA_COMPLETED_LIST=1;EON_TEST_MCGA_COMPLETED_SELECTION=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-mcga-completed-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-mcga-completed-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_MCGA_RESEARCH_RETURN=1;EON_TEST_MCGA_TIME_COMPLETION=1;EON_TEST_MCGA_REPEAT_RESEARCH=1;EON_TEST_MCGA_PRODUCTION_PREFIX=1;EON_TEST_MCGA_COMPLETED_LIST=1;EON_TEST_MCGA_COMPLETED_SELECTION=1;EON_TEST_MCGA_COMPLETED_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-map-start-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-start-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1")
        add_test(NAME millennium-dos-base-view-entry-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-base-view-entry-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_BASE_VIEW_ENTRY=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-base-first-slot-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-base-first-slot-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_BASE_VIEW_ENTRY=1;EON_TEST_EGA_BASE_FIRST_SLOT=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-base-view-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-base-view-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_BASE_VIEW_ENTRY=1;EON_TEST_EGA_BASE_VIEW_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-empty-base-slot-click-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-empty-base-slot-click-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_BASE_VIEW_ENTRY=1;EON_TEST_EGA_BASE_VIEW_RETURN=1;EON_TEST_EGA_BASE_SLOT_CLICK=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-idle-clock-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-idle-clock-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_IDLE_CLOCK=1")
        add_test(NAME millennium-dos-ega-map-f9-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        add_test(NAME millennium-dos-ega-map-f4-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        add_test(NAME millennium-dos-ega-map-f3-empty-queue-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f3-empty-queue-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F3=1")
        set_tests_properties(millennium-dos-ega-map-f4-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F4=1")
        add_test(NAME millennium-dos-ega-map-f4-right-cancel-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f4-right-cancel-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F4=1;EON_TEST_EGA_MAP_F4_RIGHT_CANCEL=1")
        add_test(NAME millennium-dos-ega-map-f4-selection-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f4-selection-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F4=1;EON_TEST_EGA_MAP_F4_SELECT=1")
        add_test(NAME millennium-dos-ega-map-f5-bulletin-prefix-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f5-bulletin-prefix-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F5=1")
        add_test(NAME millennium-dos-ega-map-f7-control-log-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f7-control-log-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F7=1")
        add_test(NAME millennium-dos-ega-map-f2-colony-setup-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f2-colony-setup-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F2=1")
        add_test(NAME millennium-dos-ega-base-analysis-background-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-base-analysis-background-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_ANALYSIS=1")
        add_test(NAME millennium-dos-ega-research-list-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-list-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1")
        add_test(NAME millennium-dos-ega-research-secondary-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-secondary-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1;EON_TEST_EGA_RESEARCH_SECONDARY=1")
        add_test(NAME millennium-dos-ega-research-debit-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-debit-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1;EON_TEST_EGA_RESEARCH_DEBIT=1")
        add_test(NAME millennium-dos-ega-research-secondary-select-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-secondary-select-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1;EON_TEST_EGA_RESEARCH_SECONDARY=1;EON_TEST_EGA_RESEARCH_SECONDARY_SELECT=1")
        add_test(NAME millennium-dos-live-busy-production-warning-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-live-busy-production-warning-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_OBJECT=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-file-panel-input-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-file-panel-input-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_PANEL_INPUT=1")
        add_test(NAME millennium-dos-ega-file-slot-save-boundary-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-file-slot-save-boundary-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_SAVE_BOUNDARY=1")
        add_test(NAME millennium-dos-ega-file-slot-load-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-colony-setup-tests
            tests/millennium_dos_colony_panel_setup_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
        target_include_directories(eon-millennium-colony-setup-tests PRIVATE src)
        target_link_libraries(eon-millennium-colony-setup-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-colony-setup-tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-colony-setup-tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-colony-setup-real-media
            COMMAND eon-millennium-colony-setup-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-colony-setup-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-colony-prefix-tests
            tests/millennium_dos_colony_panel_prefix_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
        target_include_directories(eon-millennium-colony-prefix-tests PRIVATE src)
        target_link_libraries(eon-millennium-colony-prefix-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-colony-prefix-tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-colony-prefix-tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-colony-prefix-real-media
            COMMAND eon-millennium-colony-prefix-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-colony-prefix-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-colony-allocation-tests
            tests/millennium_dos_colony_allocation_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp src/game_text_localization.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/engine/millennium_dos_post_gx_table_call_eon.cpp
            src/engine/millennium_dos_int93_text_session.cpp src/data/millennium_dos_text_driver.cpp)
        target_include_directories(eon-millennium-colony-allocation-tests PRIVATE src)
        target_link_libraries(eon-millennium-colony-allocation-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE /UNDEBUG)
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE /Gy)
            target_link_options(eon-millennium-colony-allocation-tests PRIVATE /OPT:REF)
        elseif(APPLE)
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-colony-allocation-tests PRIVATE -Wl,-dead_strip)
        else()
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-colony-allocation-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-colony-allocation-tests PRIVATE -Wl,--gc-sections)
        endif()
        add_test(NAME millennium-dos-colony-allocation-real-media
            COMMAND eon-millennium-colony-allocation-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-colony-allocation-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-colony-bulletin-source-tests
            tests/millennium_dos_colony_bulletin_source_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
        target_include_directories(eon-millennium-colony-bulletin-source-tests PRIVATE src)
        target_link_libraries(eon-millennium-colony-bulletin-source-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-colony-bulletin-source-tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-colony-bulletin-source-tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-colony-bulletin-source-real-media
            COMMAND eon-millennium-colony-bulletin-source-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-colony-bulletin-source-real-media PROPERTIES SKIP_RETURN_CODE 77)
        foreach(eon_colony_test IN ITEMS colony_destination target_map_restore target_preview target_preview_text unassigned_research_output command_home_order research_object_list research_object_list_rows)
            string(REPLACE "_" "-" eon_colony_test_name "${eon_colony_test}")
            add_executable(eon-millennium-${eon_colony_test_name}-tests
                tests/millennium_dos_${eon_colony_test}_test.cpp
                src/data/zip_archive.cpp src/data/sha256.cpp
                src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
            target_include_directories(eon-millennium-${eon_colony_test_name}-tests PRIVATE src)
            target_link_libraries(eon-millennium-${eon_colony_test_name}-tests PRIVATE ZLIB::ZLIB)
            if(MSVC)
                target_compile_options(eon-millennium-${eon_colony_test_name}-tests PRIVATE /UNDEBUG)
            else()
                target_compile_options(eon-millennium-${eon_colony_test_name}-tests PRIVATE -UNDEBUG)
            endif()
            add_test(NAME millennium-dos-${eon_colony_test_name}-real-media
                COMMAND eon-millennium-${eon_colony_test_name}-tests
                    "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
            set_tests_properties(millennium-dos-${eon_colony_test_name}-real-media PROPERTIES SKIP_RETURN_CODE 77)
        endforeach()
        add_executable(eon-millennium-command-list-hit-tests
            tests/millennium_dos_command_list_hit_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
        target_include_directories(eon-millennium-command-list-hit-tests PRIVATE src)
        target_link_libraries(eon-millennium-command-list-hit-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-command-list-hit-tests PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-command-list-hit-tests PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-command-list-hit-real-media
            COMMAND eon-millennium-command-list-hit-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-command-list-hit-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-industry-prefix-tests
            tests/millennium_dos_industry_panel_prefix_test.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp)
        target_include_directories(eon-millennium-industry-prefix-tests PRIVATE src)
        target_link_libraries(eon-millennium-industry-prefix-tests PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-dos-industry-prefix-real-media
            COMMAND eon-millennium-industry-prefix-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-industry-prefix-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-industry-host-tests
            tests/millennium_dos_industry_panel_host_test.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/engine/millennium_dos_int93_text_session.cpp
            src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
            src/engine/millennium_dos_video_function_zero_eon_compatibility.cpp
            src/data/millennium_dos_text_driver.cpp src/data/millennium_dos_video_driver.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp src/game_text_localization.cpp)
        target_include_directories(eon-millennium-industry-host-tests PRIVATE src)
        target_link_libraries(eon-millennium-industry-host-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-industry-host-tests PRIVATE /UNDEBUG)
            target_compile_options(eon-millennium-industry-host-tests PRIVATE /Gy)
            target_link_options(eon-millennium-industry-host-tests PRIVATE /OPT:REF)
        elseif(APPLE)
            target_compile_options(eon-millennium-industry-host-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-industry-host-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-industry-host-tests PRIVATE -Wl,-dead_strip)
        else()
            target_compile_options(eon-millennium-industry-host-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-industry-host-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-industry-host-tests PRIVATE -Wl,--gc-sections)
        endif()
        add_test(NAME millennium-dos-industry-host-real-media
            COMMAND eon-millennium-industry-host-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-industry-host-real-media PROPERTIES SKIP_RETURN_CODE 77)
        add_executable(eon-millennium-file-selection-tests
            tests/millennium_dos_file_panel_selection_test.cpp
            src/engine/millennium_dos_post_gx_table_call_eon.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-file-selection-tests PRIVATE src)
        target_link_libraries(eon-millennium-file-selection-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-industry-prefix-tests PRIVATE /UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE /UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE /Gy)
            target_link_options(eon-millennium-file-selection-tests PRIVATE /OPT:REF)
        elseif(APPLE)
            target_compile_options(eon-millennium-industry-prefix-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-file-selection-tests PRIVATE -Wl,-dead_strip)
        else()
            target_compile_options(eon-millennium-industry-prefix-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE -UNDEBUG)
            target_compile_options(eon-millennium-file-selection-tests PRIVATE -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-file-selection-tests PRIVATE -Wl,--gc-sections)
        endif()
        add_test(NAME millennium-dos-file-selection-real-media
            COMMAND eon-millennium-file-selection-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-file-selection-real-media PROPERTIES SKIP_RETURN_CODE 77)
        foreach(eon_map_test IN ITEMS target_hover map_target_screen map_target_return target_order_redraw target_order_text target_order_map_resume map_input_alias target_order_ega_cursor colony_list_service research_screen_save_host research_screen_finish research_object_map_return home_order_text home_order_text_render home_order_text_presentation home_order_text_transition home_order_mcga_presentation home_order_status home_order_category home_order_value home_order_date home_order_eta home_order_eta_tail home_order_return)
        string(REPLACE "_" "-" eon_map_test_name "${eon_map_test}")
        add_executable(eon-millennium-${eon_map_test_name}-tests
            tests/millennium_dos_${eon_map_test}_test.cpp
            src/engine/millennium_dos_post_gx_table_call_eon.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/data/zip_archive.cpp src/data/sha256.cpp)
        if(eon_map_test STREQUAL "research_screen_save_host" OR eon_map_test STREQUAL "research_screen_finish")
            target_sources(eon-millennium-${eon_map_test_name}-tests PRIVATE
                src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
                src/engine/millennium_dos_video_function_zero_eon_compatibility.cpp
                src/data/millennium_dos_video_driver.cpp)
        endif()
        if(eon_map_test STREQUAL "research_screen_finish" OR eon_map_test STREQUAL "research_object_map_return"
            OR eon_map_test STREQUAL "target_order_text" OR eon_map_test STREQUAL "home_order_text" OR eon_map_test STREQUAL "home_order_text_render"
            OR eon_map_test STREQUAL "home_order_status" OR eon_map_test STREQUAL "home_order_category"
            OR eon_map_test STREQUAL "home_order_date" OR eon_map_test STREQUAL "home_order_eta"
            OR eon_map_test STREQUAL "home_order_eta_tail" OR eon_map_test STREQUAL "home_order_return")
            target_sources(eon-millennium-${eon_map_test_name}-tests PRIVATE
                src/engine/millennium_dos_int93_text_session.cpp src/data/millennium_dos_text_driver.cpp)
        endif()
        if(eon_map_test STREQUAL "target_order_text" OR eon_map_test STREQUAL "home_order_text_presentation" OR eon_map_test STREQUAL "home_order_text_render"
            OR eon_map_test STREQUAL "home_order_status" OR eon_map_test STREQUAL "home_order_category"
            OR eon_map_test STREQUAL "home_order_date" OR eon_map_test STREQUAL "home_order_eta"
            OR eon_map_test STREQUAL "home_order_eta_tail" OR eon_map_test STREQUAL "home_order_return")
            target_sources(eon-millennium-${eon_map_test_name}-tests PRIVATE src/game_text_localization.cpp)
        endif()
        if(eon_map_test STREQUAL "home_order_text_transition")
            target_sources(eon-millennium-${eon_map_test_name}-tests PRIVATE src/engine/millennium_dos_native_process.cpp)
        endif()
        target_include_directories(eon-millennium-${eon_map_test_name}-tests PRIVATE src)
        target_link_libraries(eon-millennium-${eon_map_test_name}-tests PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-${eon_map_test_name}-tests PRIVATE /UNDEBUG /Gy)
            target_link_options(eon-millennium-${eon_map_test_name}-tests PRIVATE /OPT:REF)
        elseif(APPLE)
            target_compile_options(eon-millennium-${eon_map_test_name}-tests PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-${eon_map_test_name}-tests PRIVATE -Wl,-dead_strip)
        else()
            target_compile_options(eon-millennium-${eon_map_test_name}-tests PRIVATE -UNDEBUG -ffunction-sections -fdata-sections)
            target_link_options(eon-millennium-${eon_map_test_name}-tests PRIVATE -Wl,--gc-sections)
        endif()
        add_test(NAME millennium-dos-${eon_map_test_name}-real-media
            COMMAND eon-millennium-${eon_map_test_name}-tests
                "${EON_DIRECT_DATA_DIR}/Millennium-Return-to-Earth_DOS_EN.zip")
        set_tests_properties(millennium-dos-${eon_map_test_name}-real-media PROPERTIES SKIP_RETURN_CODE 77)
        endforeach()
        set_tests_properties(millennium-dos-ega-file-slot-load-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD=1")
        add_test(NAME millennium-dos-ega-loaded-research-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-loaded-research-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD=1;EON_TEST_EGA_LOADED_RESEARCH=1;EON_TEST_EGA_KIND_ZERO_SUSPENDED=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-loaded-research-progress-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-loaded-research-progress-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD=1;EON_TEST_EGA_LOADED_RESEARCH=1;EON_TEST_EGA_LOADED_CONTINUE=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1;EON_TEST_EGA_RESEARCH_PROGRESS=1"
            TIMEOUT 1200)
        foreach(slot RANGE 2 4)
            add_test(NAME millennium-dos-ega-file-slot-missing-${slot}-real-media
                COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
            set_tests_properties(millennium-dos-ega-file-slot-missing-${slot}-real-media PROPERTIES
                ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD_MISSING=${slot}")
        endforeach()
        add_test(NAME millennium-dos-ega-file-slot-roundtrip-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-file-slot-roundtrip-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_ROUNDTRIP=1"
            TIMEOUT 1200)
        if(DEFINED ENV{EON_TEST_STRICT_SLOT_SAVE})
            add_test(NAME millennium-dos-ega-file-slot-save-complete-real-media
                COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
            set_tests_properties(millennium-dos-ega-file-slot-save-complete-real-media PROPERTIES
                ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_SAVE=1")
        endif()
        add_test(NAME millennium-dos-ega-research-panel-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-panel-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_PANEL=1")
        add_test(NAME millennium-dos-ega-research-progress-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-research-progress-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESEARCH_LIST=1;EON_TEST_EGA_RESEARCH_PROGRESS=1")
        add_test(NAME millennium-dos-ega-base-energy-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-base-energy-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_ENERGY=1")
        add_test(NAME millennium-dos-ega-planet-info-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-planet-info-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_PLANET=1")
        add_test(NAME millennium-dos-ega-resource-panel-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-resource-panel-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_RESOURCE=1")
        add_test(NAME millennium-dos-ega-resource-toggle-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-resource-toggle-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_RESOURCE_TOGGLE=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-energy-numbers-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-energy-numbers-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_ENERGY=1;EON_TEST_EGA_ENERGY_NUMBERS=1")
        add_test(NAME millennium-dos-ega-energy-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-energy-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_ENERGY=1;EON_TEST_EGA_ENERGY_NUMBERS=1;EON_TEST_EGA_ENERGY_RETURN=1")
        set_tests_properties(millennium-dos-ega-map-f9-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_MAP_F9=1")
        add_test(NAME millennium-dos-ega-map-f10-calendar-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-map-f10-calendar-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_CALENDAR=1")
        add_test(NAME millennium-dos-ega-calendar-research-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-calendar-research-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_CALENDAR_RESEARCH=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-loaded-research-hour-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-loaded-research-hour-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD=1;EON_TEST_EGA_LOADED_RESEARCH=1;EON_TEST_EGA_ORIGINAL_SAVE_HOUR=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-ega-loaded-research-completion-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-ega-loaded-research-completion-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_FILE_SLOT_LOAD=1;EON_TEST_EGA_ORIGINAL_SAVE_DAY=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-kind-one-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-kind-one-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_CALENDAR_RESEARCH=1;EON_TEST_EGA_KIND_ONE_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-kind-three-return-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-kind-three-return-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_CALENDAR_RESEARCH=1;EON_TEST_EGA_KIND_THREE_RETURN=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-kind-zero-suspended-real-media
            COMMAND eon-native-tests --direct-title-runtime "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-kind-zero-suspended-real-media PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR};EON_TEST_EGA_ONLY=1;EON_TEST_EGA_MAP_START=1;EON_TEST_EGA_CALENDAR_RESEARCH=1;EON_TEST_EGA_KIND_ZERO_SUSPENDED=1"
            TIMEOUT 1200)
        add_test(NAME millennium-dos-native-bios-return-real-media
            COMMAND eon-native-tests --millennium-dos-native-bios-return
                "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2")
        set_tests_properties(millennium-dos-native-bios-return-real-media PROPERTIES
            SKIP_RETURN_CODE 77
            TIMEOUT 180)
        add_executable(eon-millennium-dos-video-function-six-mcga-register-setup-test
            tests/millennium_dos_video_function_six_mcga_register_setup_test.cpp
            src/engine/millennium_dos_post_gx_mcga_setup_eon.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_memory_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_caller_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_call_session.cpp
            src/engine/native_runtime_memory.cpp
            src/engine/millennium_dos_video_function_six_mcga_register_setup_session.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-register-setup-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-register-setup-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-register-setup-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-register-setup-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-register-setup-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-video-function-six-mcga-helper-test
            tests/millennium_dos_video_function_six_mcga_helper_test.cpp
            src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-helper-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-helper-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-helper-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-helper-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-helper-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-video-function-six-mcga-copy-loop-test
            tests/millennium_dos_video_function_six_mcga_copy_loop_test.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_memory_session.cpp
            src/engine/bounded_memory_transfer.cpp
            src/engine/native_runtime_memory.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-copy-loop-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-copy-loop-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-copy-loop-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-copy-loop-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-copy-loop-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-video-function-six-mcga-caller-test
            tests/millennium_dos_video_function_six_mcga_caller_test.cpp
            src/engine/millennium_dos_video_function_six_mcga_caller_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_register_setup_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_memory_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_table_session.cpp
            src/engine/bounded_memory_transfer.cpp
            src/engine/native_runtime_memory.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-caller-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-caller-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-caller-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-caller-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-caller-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-video-function-six-mcga-overlay-loop-test
            tests/millennium_dos_video_function_six_mcga_overlay_loop_test.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_loop_session.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-overlay-loop-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-overlay-loop-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-overlay-loop-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-overlay-loop-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-overlay-loop-test "${EON_DIRECT_DATA_DIR}")
        add_executable(eon-millennium-dos-video-function-six-mcga-overlay-call-test
            tests/millennium_dos_video_function_six_mcga_overlay_call_test.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_call_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_loop_session.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-video-function-six-mcga-overlay-call-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-video-function-six-mcga-overlay-call-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-video-function-six-mcga-overlay-call-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-video-function-six-mcga-overlay-call-real-media
            COMMAND eon-millennium-dos-video-function-six-mcga-overlay-call-test "${EON_DIRECT_DATA_DIR}")
    endif()
    add_executable(eon-game-text-localization-tests
        tests/game_text_localization_tests.cpp
        src/game_text_localization.cpp
        src/i18n.cpp
        src/platform/resource_paths.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-game-text-localization-tests PRIVATE src)
    if(MSVC)
        target_compile_options(eon-game-text-localization-tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-game-text-localization-tests PRIVATE -UNDEBUG)
    endif()
    target_compile_definitions(eon-game-text-localization-tests PRIVATE
        EON_LOCALE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/po")
    if(EON_DIRECT_DATA_DIR)
        target_compile_definitions(eon-game-text-localization-tests PRIVATE
            EON_DIRECT_DATA_DIR="${EON_DIRECT_DATA_DIR}")
    endif()
    add_test(NAME game-text-localization COMMAND eon-game-text-localization-tests)
    add_executable(eon-shuttle-overlay-test tests/shuttle_overlay_test.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp src/data/sha256.cpp)
    target_include_directories(eon-shuttle-overlay-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-shuttle-overlay-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-shuttle-overlay-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME shuttle-overlay COMMAND eon-shuttle-overlay-test "${CMAKE_CURRENT_SOURCE_DIR}/po")
    add_executable(eon-shuttle-craft-overlay-test tests/shuttle_craft_overlay_test.cpp
        src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp src/data/sha256.cpp)
    target_include_directories(eon-shuttle-craft-overlay-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-shuttle-craft-overlay-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-shuttle-craft-overlay-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME shuttle-craft-overlay COMMAND eon-shuttle-craft-overlay-test "${CMAKE_CURRENT_SOURCE_DIR}/po")
    add_executable(eon-resource-paths-test
        tests/resource_paths_test.cpp
        src/i18n.cpp
        src/platform/resource_paths.cpp)
    target_include_directories(eon-resource-paths-test PRIVATE src)
    # This test's path contract is expressed with assert(), so keep the checks
    # active in Release builds just like the native preservation tests.
    if(MSVC)
        target_compile_options(eon-resource-paths-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-resource-paths-test PRIVATE -UNDEBUG)
    endif()
    if(EON_DEVELOPER_RESOURCE_FALLBACKS)
        target_compile_definitions(eon-resource-paths-test PRIVATE
            EON_DEVELOPER_RESOURCE_FALLBACKS=1
            EON_SOURCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}"
            EON_LOCALE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/po")
    endif()
    add_test(NAME relocated-resource-paths
        COMMAND eon-resource-paths-test "${EON_TEST_TMPDIR}")
    set_tests_properties(relocated-resource-paths PROPERTIES
        ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
    add_executable(eon-millennium-dos-gx-mode4-planar-test
        tests/millennium_dos_gx_mode4_planar_test.cpp
        src/engine/millennium_dos_gx_mode4_planar.cpp)
    target_include_directories(eon-millennium-dos-gx-mode4-planar-test PRIVATE src)
    add_test(NAME millennium-dos-gx-mode4-planar
        COMMAND eon-millennium-dos-gx-mode4-planar-test)
    add_executable(eon-native-runtime-memory-tests
        tests/native_runtime_memory_tests.cpp
        src/data/sha256.cpp
        src/engine/bounded_memory_transfer.cpp
        src/engine/deuteros_amiga_title_planar_patch.cpp
        src/engine/native_runtime_memory.cpp)
    target_include_directories(eon-native-runtime-memory-tests PRIVATE src)
    if(MSVC)
        target_compile_options(eon-native-runtime-memory-tests PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-native-runtime-memory-tests PRIVATE -UNDEBUG)
    endif()
    add_test(NAME native-runtime-memory COMMAND eon-native-runtime-memory-tests)
    add_executable(eon-standard-pc-int1c-clock-test tests/standard_pc_int1c_delivery_clock_test.cpp)
    target_include_directories(eon-standard-pc-int1c-clock-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-standard-pc-int1c-clock-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-standard-pc-int1c-clock-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME standard-pc-int1c-clock COMMAND eon-standard-pc-int1c-clock-test)
    add_executable(eon-sibm-irq0-model-test tests/millennium_dos_sibm_irq0_model_test.cpp src/data/sha256.cpp)
    target_include_directories(eon-sibm-irq0-model-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-sibm-irq0-model-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-sibm-irq0-model-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-dos-sibm-irq0-model COMMAND eon-sibm-irq0-model-test)
    add_executable(eon-parser-mutation-stress-test
        tests/parser_mutation_stress_test.cpp
        src/data/zip_archive.cpp
        src/data/atari_st_stx.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-parser-mutation-stress-test PRIVATE src)
    target_link_libraries(eon-parser-mutation-stress-test PRIVATE ZLIB::ZLIB)
    add_test(NAME parser-mutation-stress COMMAND eon-parser-mutation-stress-test)
    add_executable(eon-deuteros-amiga-title-descriptor-model-test
        tests/deuteros_amiga_title_descriptor_model_test.cpp
        src/engine/deuteros_amiga_title_descriptor_model.cpp)
    target_include_directories(eon-deuteros-amiga-title-descriptor-model-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-title-descriptor-model-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-title-descriptor-model-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-title-descriptor-model
        COMMAND eon-deuteros-amiga-title-descriptor-model-test)
    add_executable(eon-deuteros-amiga-interrupt-worker-test
        tests/deuteros_amiga_interrupt_worker_test.cpp
        src/data/deuteros_amiga_interrupt_worker.cpp)
    target_include_directories(eon-deuteros-amiga-interrupt-worker-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-interrupt-worker-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-interrupt-worker-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME deuteros-amiga-interrupt-worker COMMAND eon-deuteros-amiga-interrupt-worker-test)
    add_executable(eon-deuteros-amiga-interrupt-worker-media-test
        tests/deuteros_amiga_interrupt_worker_media_test.cpp
        src/data/amiga_adf.cpp
        src/data/amiga_ofs.cpp
        src/data/deuteros_amiga_data_disk.cpp
        src/data/deuteros_amiga_interrupt_worker.cpp
        src/data/deuteros_amiga_vblank_callback.cpp
        src/data/deuteros_amiga_loader.cpp
        src/data/sha256.cpp
        src/data/zip_archive.cpp)
    target_include_directories(eon-deuteros-amiga-interrupt-worker-media-test PRIVATE src)
    target_link_libraries(eon-deuteros-amiga-interrupt-worker-media-test PRIVATE ZLIB::ZLIB)
    if(MSVC)
        target_compile_options(eon-deuteros-amiga-interrupt-worker-media-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-deuteros-amiga-interrupt-worker-media-test PRIVATE -UNDEBUG)
    endif()
    if(EON_DIRECT_DATA_DIR)
        add_test(NAME deuteros-amiga-interrupt-worker-real-media
            COMMAND eon-deuteros-amiga-interrupt-worker-media-test "${EON_DIRECT_DATA_DIR}")
    endif()
    add_executable(eon-atari-st-prg-load-session-test
        tests/atari_st_prg_load_session_test.cpp
        tests/millennium_atari_post_config_read_policy_test.hpp
        src/engine/atari_st_prg_load_session.cpp
        src/engine/millennium_atari_bootstrap_session.cpp
        src/engine/millennium_atari_read_only_gemdos_session.cpp
        src/engine/millennium_atari_config_consumer_session.cpp
        src/engine/millennium_atari_post_config_entry_session.cpp
        src/engine/native_runtime_memory.cpp
        src/data/atari_st_prg.cpp
        src/data/fat12.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-atari-st-prg-load-session-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-atari-st-prg-load-session-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-atari-st-prg-load-session-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME atari-st-prg-native-load COMMAND eon-atari-st-prg-load-session-test)
    add_executable(eon-millennium-atari-post-config-rts-policy-test
        tests/millennium_atari_post_config_rts_policy_test.cpp
        src/engine/native_runtime_memory.cpp
        src/engine/bounded_memory_transfer.cpp
        src/data/sha256.cpp)
    target_include_directories(eon-millennium-atari-post-config-rts-policy-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-millennium-atari-post-config-rts-policy-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-millennium-atari-post-config-rts-policy-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME millennium-atari-post-config-rts-policy
        COMMAND eon-millennium-atari-post-config-rts-policy-test)
    if(EON_DIRECT_DATA_DIR)
        add_test(NAME millennium-atari-exact-disk-real-media
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/run_atari_exact_disk_test.py"
                "$<TARGET_FILE:eon-atari-st-prg-load-session-test>" "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-atari-exact-disk-real-media PROPERTIES
            SKIP_RETURN_CODE 77 ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
    endif()
    add_executable(eon-m68k-executor-test
        tests/m68k_executor_test.cpp
        src/data/m68k_executor.cpp)
    target_include_directories(eon-m68k-executor-test PRIVATE src)
    if(MSVC)
        target_compile_options(eon-m68k-executor-test PRIVATE /UNDEBUG)
    else()
        target_compile_options(eon-m68k-executor-test PRIVATE -UNDEBUG)
    endif()
    add_test(NAME bounded-m68k-executor COMMAND eon-m68k-executor-test)
    add_test(NAME cli-default-data-read-only
        COMMAND "${Python3_EXECUTABLE}"
            "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_default_data_test.py"
            "$<TARGET_FILE:project-eon>")
    set_tests_properties(cli-default-data-read-only PROPERTIES
        ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
    if(EON_REPLAY_FIXTURE_DIR)
        if(NOT EON_REPLAY_CAPTURE_DIR OR NOT EON_REPLAY_CAPTURE_KIND)
            message(FATAL_ERROR
                "EON_REPLAY_CAPTURE_DIR and EON_REPLAY_CAPTURE_KIND are required with EON_REPLAY_FIXTURE_DIR")
        endif()
        add_test(NAME verify-external-replay-fixture
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_replay_fixture.py"
                --fixture "${EON_REPLAY_FIXTURE_DIR}"
                --capture "${EON_REPLAY_CAPTURE_DIR}"
                --capture-kind "${EON_REPLAY_CAPTURE_KIND}")
    endif()
    # Commercial game data is never available in CI. A developer build that
    # supplies the complete in-scope archive corpus receives a separate
    # black-box launch test for every supported platform path. Do not point
    # this at an installed direct-data directory: that has a focused test.
    if(EON_REAL_DATA_DIR)
        add_executable(eon-millennium-amiga-viewport-io-prefix-test
            tests/millennium_amiga_viewport_io_prefix_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-viewport-io-prefix-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-viewport-io-prefix-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-viewport-io-prefix-real-media
            COMMAND eon-millennium-amiga-viewport-io-prefix-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-graphics-packets-test
            tests/millennium_amiga_graphics_unpack_packets_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-graphics-packets-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-graphics-packets-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-graphics-packets-real-media
            COMMAND eon-millennium-amiga-graphics-packets-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-next-graphics-packets-test
            tests/millennium_amiga_graphics_unpack_next_packets_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-next-graphics-packets-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-next-graphics-packets-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-next-graphics-packets-real-media
            COMMAND eon-millennium-amiga-next-graphics-packets-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-word-graphics-packets-test
            tests/millennium_amiga_graphics_unpack_word_packets_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-word-graphics-packets-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-word-graphics-packets-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-word-graphics-packets-real-media
            COMMAND eon-millennium-amiga-word-graphics-packets-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-row-graphics-packet-test
            tests/millennium_amiga_graphics_unpack_row_packet_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-row-graphics-packet-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-row-graphics-packet-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-row-graphics-packet-real-media
            COMMAND eon-millennium-amiga-row-graphics-packet-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-literal-graphics-packet-test
            tests/millennium_amiga_graphics_unpack_literal_packet_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-literal-graphics-packet-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-literal-graphics-packet-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-literal-graphics-packet-real-media
            COMMAND eon-millennium-amiga-literal-graphics-packet-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-second-row-graphics-packet-test
            tests/millennium_amiga_graphics_unpack_second_row_packet_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-second-row-graphics-packet-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-second-row-graphics-packet-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-second-row-graphics-packet-real-media
            COMMAND eon-millennium-amiga-second-row-graphics-packet-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-third-row-graphics-packets-test
            tests/millennium_amiga_graphics_unpack_third_row_packets_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-third-row-graphics-packets-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-third-row-graphics-packets-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-third-row-graphics-packets-real-media
            COMMAND eon-millennium-amiga-third-row-graphics-packets-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-fourth-row-graphics-packets-test
            tests/millennium_amiga_graphics_unpack_fourth_row_packets_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-fourth-row-graphics-packets-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-fourth-row-graphics-packets-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-fourth-row-graphics-packets-real-media
            COMMAND eon-millennium-amiga-fourth-row-graphics-packets-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-fifth-sixth-graphics-rows-test
            tests/millennium_amiga_graphics_unpack_fifth_sixth_rows_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-fifth-sixth-graphics-rows-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-fifth-sixth-graphics-rows-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-fifth-sixth-graphics-rows-real-media
            COMMAND eon-millennium-amiga-fifth-sixth-graphics-rows-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-long-graphics-repeat-test
            tests/millennium_amiga_graphics_unpack_long_repeat_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-long-graphics-repeat-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-long-graphics-repeat-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-long-graphics-repeat-real-media
            COMMAND eon-millennium-amiga-long-graphics-repeat-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-record-test tests/shuttle_record_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp)
        target_include_directories(eon-deuteros-shuttle-record-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-record-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-record-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-record-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-record-real-media
            COMMAND eon-deuteros-shuttle-record-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-display-number-test tests/shuttle_display_number_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp)
        target_include_directories(eon-deuteros-shuttle-display-number-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-display-number-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-display-number-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-display-number-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-display-number-real-media
            COMMAND eon-deuteros-shuttle-display-number-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-display-coordinate-test tests/shuttle_display_coordinate_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp)
        target_include_directories(eon-deuteros-shuttle-display-coordinate-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-display-coordinate-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-display-coordinate-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-display-coordinate-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-display-coordinate-real-media
            COMMAND eon-deuteros-shuttle-display-coordinate-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-response-step-test tests/shuttle_response_step_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp)
        target_include_directories(eon-deuteros-shuttle-response-step-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-response-step-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-response-step-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-response-step-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-response-step-real-media
            COMMAND eon-deuteros-shuttle-response-step-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-panel-copy-test tests/shuttle_panel_copy_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-deuteros-shuttle-panel-copy-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-panel-copy-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-panel-copy-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-panel-copy-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-panel-copy-real-media
            COMMAND eon-deuteros-shuttle-panel-copy-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-callback-test tests/shuttle_callback_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-deuteros-shuttle-callback-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-callback-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-callback-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-callback-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-callback-real-media
            COMMAND eon-deuteros-shuttle-callback-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-status-test tests/shuttle_status_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-deuteros-shuttle-status-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-status-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-status-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-status-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-status-real-media
            COMMAND eon-deuteros-shuttle-status-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-indexed-test tests/shuttle_indexed_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-deuteros-shuttle-indexed-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-indexed-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-indexed-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-indexed-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-indexed-real-media
            COMMAND eon-deuteros-shuttle-indexed-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-ground-test tests/shuttle_ground_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp
            src/data/sha256.cpp src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp)
        target_include_directories(eon-deuteros-shuttle-ground-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-ground-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-ground-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-ground-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-ground-real-media
            COMMAND eon-deuteros-shuttle-ground-test "${EON_REAL_DATA_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/po")
        add_executable(eon-deuteros-shuttle-name-test tests/shuttle_name_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-deuteros-shuttle-name-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-name-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-name-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-name-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-name-real-media
            COMMAND eon-deuteros-shuttle-name-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-deuteros-shuttle-fuel-test tests/shuttle_fuel_test.cpp
            src/engine/native_runtime_memory.cpp src/data/amiga_adf.cpp src/data/zip_archive.cpp
            src/data/sha256.cpp src/game_text_localization.cpp src/i18n.cpp src/platform/resource_paths.cpp)
        target_include_directories(eon-deuteros-shuttle-fuel-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-fuel-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-fuel-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-fuel-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-fuel-real-media
            COMMAND eon-deuteros-shuttle-fuel-test "${EON_REAL_DATA_DIR}" "${CMAKE_CURRENT_SOURCE_DIR}/po")
        add_executable(eon-deuteros-shuttle-glyph-test tests/shuttle_glyph_draw_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp
            src/engine/native_runtime_memory.cpp)
        target_include_directories(eon-deuteros-shuttle-glyph-test PRIVATE src)
        target_link_libraries(eon-deuteros-shuttle-glyph-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-deuteros-shuttle-glyph-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-deuteros-shuttle-glyph-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME deuteros-amiga-shuttle-glyph-real-media
            COMMAND eon-deuteros-shuttle-glyph-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-graphics-decoder-test
            tests/millennium_amiga_graphics_unpack_decoder_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-graphics-decoder-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-graphics-decoder-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-graphics-decoder-real-media
            COMMAND eon-millennium-amiga-graphics-decoder-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-full-unpack-test
            tests/millennium_amiga_graphics_unpack_full_adapter_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-full-unpack-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-full-unpack-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-full-unpack-real-media
            COMMAND eon-millennium-amiga-full-unpack-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-palette-transition-test
            tests/millennium_amiga_palette_transition_prefix_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-palette-transition-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-palette-transition-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-palette-transition-real-media
            COMMAND eon-millennium-amiga-palette-transition-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-palette-sample-test
            tests/millennium_amiga_palette_sample_test.cpp src/engine/native_runtime_memory.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-palette-sample-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-palette-sample-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-palette-sample-real-media
            COMMAND eon-millennium-amiga-palette-sample-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-palette-return-test
            tests/millennium_amiga_palette_service_return_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-palette-return-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-palette-return-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-palette-return-real-media
            COMMAND eon-millennium-amiga-palette-return-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-table-initialization-test
            tests/millennium_amiga_table_initialization_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-table-initialization-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-table-initialization-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-table-initialization-real-media
            COMMAND eon-millennium-amiga-table-initialization-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-palette-wait-test
            tests/millennium_amiga_palette_wait_prefix_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-palette-wait-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-palette-wait-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-palette-wait-real-media
            COMMAND eon-millennium-amiga-palette-wait-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-boot-motor-return-test
            tests/millennium_amiga_boot_motor_return_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-boot-motor-return-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-boot-motor-return-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-boot-motor-return-real-media
            COMMAND eon-millennium-amiga-boot-motor-return-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-boot-read-test
            tests/millennium_amiga_boot_read_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-boot-read-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-boot-read-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-boot-read-real-media
            COMMAND eon-millennium-amiga-boot-read-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-boot-stack-test
            tests/millennium_amiga_boot_stack_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-boot-stack-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-boot-stack-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-boot-stack-real-media
            COMMAND eon-millennium-amiga-boot-stack-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-boot-stage-snapshot-test
            tests/millennium_amiga_boot_stage_snapshot_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-boot-stage-snapshot-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-boot-stage-snapshot-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-boot-stage-snapshot-real-media
            COMMAND eon-millennium-amiga-boot-stage-snapshot-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-amiga-boot-illegal-handler-test
            tests/millennium_amiga_boot_illegal_handler_test.cpp
            src/data/amiga_adf.cpp src/data/zip_archive.cpp src/data/sha256.cpp)
        target_include_directories(eon-millennium-amiga-boot-illegal-handler-test PRIVATE src)
        target_link_libraries(eon-millennium-amiga-boot-illegal-handler-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-amiga-boot-illegal-handler-real-media
            COMMAND eon-millennium-amiga-boot-illegal-handler-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-dos-post-gx-ega-bridge-test
            tests/millennium_dos_post_gx_ega_bridge_test.cpp
            src/engine/millennium_dos_post_gx_record_render_eon.cpp
            src/engine/millennium_dos_title_mcga_function_nineteen_eon.cpp
            src/engine/millennium_dos_post_gx_mcga_video_workspace_eon.cpp
            src/engine/millennium_dos_post_gx_ega_return_eon.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_memory_session.cpp
            src/engine/millennium_dos_post_gx_caller_preparation_eon.cpp
            src/engine/millennium_dos_post_gx_mcga_setup_eon.cpp
            src/engine/millennium_dos_video_function_six_mcga_register_setup_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_helper_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_caller_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_copy_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_loop_session.cpp
            src/engine/millennium_dos_video_function_six_mcga_overlay_call_session.cpp
            src/engine/millennium_dos_ega_unaligned_entry_session.cpp
            src/engine/millennium_dos_post_gx_ega_bridge_eon.cpp
            src/engine/millennium_dos_post_gx_ega_copy_eon.cpp
            src/engine/millennium_dos_gx_mode4_planar.cpp
            src/engine/millennium_dos_gx_type_two_decode.cpp
            src/engine/millennium_dos_video_function_six_ega_setup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_plane_copy_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_session.cpp
            src/engine/millennium_dos_video_function_six_ega_register_select_session.cpp
            src/engine/millennium_dos_video_function_six_ega_prepare_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_call_session.cpp
            src/engine/millennium_dos_video_function_six_ega_lookup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_alignment_session.cpp
            src/engine/native_runtime_memory.cpp
            src/engine/bounded_memory_transfer.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp
            src/data/zip_archive.cpp)
        target_include_directories(eon-millennium-dos-post-gx-ega-bridge-test PRIVATE src)
        target_link_libraries(eon-millennium-dos-post-gx-ega-bridge-test PRIVATE ZLIB::ZLIB)
        add_test(NAME millennium-dos-post-gx-ega-bridge-real-media
            COMMAND eon-millennium-dos-post-gx-ega-bridge-test "${EON_REAL_DATA_DIR}")
        add_executable(eon-millennium-dos-file-access-error-display-test
            tests/millennium_dos_file_access_error_display_test.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/data/millennium_dos_video_driver.cpp src/data/sha256.cpp src/data/zip_archive.cpp)
        target_include_directories(eon-millennium-dos-file-access-error-display-test PRIVATE src)
        target_link_libraries(eon-millennium-dos-file-access-error-display-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-dos-file-access-error-display-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-file-access-error-display-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-file-access-error-display-real-media
            COMMAND eon-millennium-dos-file-access-error-display-test "${EON_REAL_DATA_DIR}")
        set_tests_properties(millennium-dos-file-access-error-display-real-media PROPERTIES
            SKIP_RETURN_CODE 77 ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
        add_executable(eon-millennium-dos-file-access-error-text-render-test
            tests/millennium_dos_file_access_error_text_render_test.cpp
            src/engine/native_runtime_memory.cpp src/engine/bounded_memory_transfer.cpp
            src/engine/millennium_dos_int93_text_session.cpp
            src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
            src/engine/millennium_dos_virtual_vga_eon_palette.cpp
            src/engine/millennium_dos_virtual_vga_eon_palette_block.cpp
            src/engine/millennium_dos_video_function_zero_eon_compatibility.cpp
            src/data/millennium_dos_text_driver.cpp src/data/millennium_dos_video_driver.cpp
            src/data/sha256.cpp src/data/zip_archive.cpp src/game_text_localization.cpp
            src/i18n.cpp src/platform/resource_paths.cpp)
        target_include_directories(eon-millennium-dos-file-access-error-text-render-test PRIVATE src)
        target_link_libraries(eon-millennium-dos-file-access-error-text-render-test PRIVATE ZLIB::ZLIB)
        if(MSVC)
            target_compile_options(eon-millennium-dos-file-access-error-text-render-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-file-access-error-text-render-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-file-access-error-text-render-real-media
            COMMAND eon-millennium-dos-file-access-error-text-render-test "${EON_REAL_DATA_DIR}")
        set_tests_properties(millennium-dos-file-access-error-text-render-real-media PROPERTIES
            SKIP_RETURN_CODE 77 ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}")
        # Keep test-only manifests and fixture media out of /tmp as well as
        # out of user-supplied original media. The test script rejects a
        # missing value rather than falling back to the system temp directory.
        add_test(NAME cli-real-platform-starts
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_launch_test.py"
                "$<TARGET_FILE:project-eon>"
                "${EON_REAL_DATA_DIR}")
        set_tests_properties(cli-real-platform-starts PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            # This black-box scan opens every supplied archive and exercises
            # each admitted platform.  It normally completes in under a
            # minute; keep enough room for slow physical media while turning
            # a future scanner or launch-admission hang into a useful failure.
            TIMEOUT 180)
    endif()
    if(EON_DIRECT_DATA_DIR)
        add_test(NAME cli-available-release-starts
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_available_release_test.py"
                "$<TARGET_FILE:project-eon>" "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(cli-available-release-starts PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            TIMEOUT 180)
        add_test(NAME cli-sdl-available-release-smoke
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_sdl_startup_smoke_test.py"
                "$<TARGET_FILE:project-eon>" "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(cli-sdl-available-release-smoke PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            TIMEOUT 180)
        add_executable(eon-millennium-dos-title-exec-entry-test
            tests/millennium_dos_title_exec_entry_test.cpp
            src/engine/millennium_dos_title_exec_entry_session.cpp
            src/engine/millennium_dos_title_child_compatibility_service.cpp
            src/engine/millennium_dos_title_initialization_session.cpp
            src/engine/millennium_dos_title_mcga_function_nineteen_eon.cpp
            src/engine/millennium_dos_video_function_six_clip_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_session.cpp
            src/engine/millennium_dos_video_function_six_ega_register_select_session.cpp
            src/engine/millennium_dos_video_function_six_ega_prepare_session.cpp
            src/engine/millennium_dos_video_function_six_ega_address_call_session.cpp
            src/engine/millennium_dos_video_function_six_ega_lookup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_alignment_session.cpp
            src/engine/millennium_dos_video_function_six_ega_setup_session.cpp
            src/engine/millennium_dos_video_function_six_ega_plane_copy_session.cpp
            src/engine/millennium_dos_ega_latch_xchg.cpp
            src/engine/millennium_dos_ega_unaligned_copy_session.cpp
            src/engine/millennium_dos_ega_unaligned_entry_session.cpp
            src/engine/millennium_dos_virtual_vga_eon_compatibility.cpp
            src/engine/millennium_dos_paragraph_arena.cpp
            src/engine/native_runtime_memory.cpp
            src/data/millennium_dos_video_driver.cpp
            src/data/millennium_dos_bitmap.cpp
            src/data/sha256.cpp)
        target_include_directories(eon-millennium-dos-title-exec-entry-test PRIVATE src)
        if(MSVC)
            target_compile_options(eon-millennium-dos-title-exec-entry-test PRIVATE /UNDEBUG)
        else()
            target_compile_options(eon-millennium-dos-title-exec-entry-test PRIVATE -UNDEBUG)
        endif()
        add_test(NAME millennium-dos-title-exec-entry-real-media
            COMMAND eon-millennium-dos-title-exec-entry-test "${EON_DIRECT_DATA_DIR}")
        set_tests_properties(millennium-dos-title-exec-entry-real-media PROPERTIES
            TIMEOUT 120)
        add_test(NAME cli-real-direct-directory-start
            COMMAND "${Python3_EXECUTABLE}"
                "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_direct_directory_test.py"
                "$<TARGET_FILE:project-eon>"
                "${EON_DIRECT_DATA_DIR}/millennium-return-to-earth-2-2")
        set_tests_properties(cli-real-direct-directory-start PROPERTIES
            ENVIRONMENT "EON_TEST_TMPDIR=${EON_TEST_TMPDIR}"
            TIMEOUT 180)
    endif()
endif()

# Distribution packages deliberately contain no commercial game media. The
# executable creates/uses its data directory and reads user-supplied archives
# and disk images in place through the verified scanners.
include(GNUInstallDirs)
# Do not inherit a developer workstation's umask into a distributable DEB or
# RPM.  In particular, a group-writable `/usr/share` tree is rejected by
# Debian-quality tooling and is not an appropriate permission contract for a
# read-only launcher resource bundle.  This affects only staging directories;
# it never changes user-supplied original media.
set(CMAKE_INSTALL_DEFAULT_DIRECTORY_PERMISSIONS
    OWNER_READ OWNER_WRITE OWNER_EXECUTE
    GROUP_READ GROUP_EXECUTE
    WORLD_READ WORLD_EXECUTE)
# Apple bundle targets require a BUNDLE destination.  Keep it separate from
# the desktop runtime rule so an iPadOS cross-build can configure and stage
# ProjectEon.app before the unsigned IPA packaging guard examines it.
if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
    install(TARGETS project-eon BUNDLE DESTINATION ".")
else()
    install(TARGETS project-eon RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}")
endif()
# A desktop macOS install is a relocatable command-line application. Resolve
# and rewrite its non-system dylib closure after the executable is installed.
# The separate CI application-bundle packaging remains unchanged.
if(APPLE AND NOT CMAKE_SYSTEM_NAME STREQUAL "iOS")
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    file(GENERATE OUTPUT "${CMAKE_CURRENT_BINARY_DIR}/install_macos_runtime-$<CONFIG>.cmake"
        CONTENT "
execute_process(COMMAND \"${Python3_EXECUTABLE}\"
  \"${CMAKE_CURRENT_SOURCE_DIR}/packaging/macos/install-runtime.py\"
  \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_BINDIR}/$<TARGET_FILE_NAME:project-eon>\"
  \"\$ENV{DESTDIR}\${CMAKE_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/project-eon\"
  \"$<TARGET_FILE_DIR:SDL3::SDL3>\"
  \"$<TARGET_FILE_DIR:SDL3_image::SDL3_image>\"
  \"$<TARGET_FILE_DIR:SDL3_ttf::SDL3_ttf>\"
  RESULT_VARIABLE result)
if(NOT result EQUAL 0)
  message(FATAL_ERROR \"macOS runtime packaging failed\")
endif()
")
    install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/install_macos_runtime-$<CONFIG>.cmake")
endif()
# Linux CI builds SDL3 and SDL_image from source, outside the distribution's
# package database.  Ship those two runtime libraries with the executable so
# DEB/RPM artifacts remain launchable without proprietary media or a
# workstation-local /usr/local SDL install.
if(UNIX AND NOT APPLE)
    # Keep bundled runtime libraries out of /usr/bin.  Their package-private
    # directory is both a normal Linux layout and an explicit loader boundary.
    set_target_properties(project-eon PROPERTIES
        INSTALL_RPATH "$ORIGIN/../${CMAKE_INSTALL_LIBDIR}/project-eon")
    install(FILES
        "$<TARGET_FILE:SDL3::SDL3>"
        "$<TARGET_SONAME_FILE:SDL3::SDL3>"
        "$<TARGET_FILE:SDL3_image::SDL3_image>"
        "$<TARGET_SONAME_FILE:SDL3_image::SDL3_image>"
        "$<TARGET_FILE:SDL3_ttf::SDL3_ttf>"
        "$<TARGET_SONAME_FILE:SDL3_ttf::SDL3_ttf>"
        DESTINATION "${CMAKE_INSTALL_LIBDIR}/project-eon")
    # Desktop packages must expose the media-free card launcher through the
    # host application menu. The entry runs only Project Eon; it names no
    # original archive, data path, or mutable save location.
    install(FILES packaging/project-eon.desktop
        DESTINATION "${CMAKE_INSTALL_DATADIR}/applications")
    # Keep one copy of the generated branding asset in the package.  The
    # freedesktop icon lookup path is a relative link to the runtime resource,
    # so it remains valid under CPack's staging root and after installation.
    install(CODE [[
file(MAKE_DIRECTORY
  "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/icons/hicolor/256x256/apps")
execute_process(
  COMMAND "${CMAKE_COMMAND}" -E create_symlink
    "../../../../project-eon/assets/branding/project-eon-logo-v2.png"
    "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/icons/hicolor/256x256/apps/project-eon.png"
  RESULT_VARIABLE eon_icon_link_result)
if(NOT eon_icon_link_result EQUAL 0)
  message(FATAL_ERROR "Unable to create the Project Eon desktop icon link")
endif()
]])
endif()
if(UNIX AND NOT APPLE)
    # Installed Linux applications use shared data, never /usr/bin/assets.
    install(DIRECTORY assets/cards
        DESTINATION "${CMAKE_INSTALL_DATADIR}/project-eon/assets"
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
    install(FILES assets/branding/project-eon-logo-v2.png
        DESTINATION "${CMAKE_INSTALL_DATADIR}/project-eon/assets/branding")
    install(DIRECTORY assets/fonts
        DESTINATION "${CMAKE_INSTALL_DATADIR}/project-eon/assets"
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
else()
    install(DIRECTORY assets/cards DESTINATION "${CMAKE_INSTALL_BINDIR}/assets"
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
    install(FILES assets/branding/project-eon-logo-v2.png
        DESTINATION "${CMAKE_INSTALL_BINDIR}/assets/branding")
    install(DIRECTORY assets/fonts DESTINATION "${CMAKE_INSTALL_BINDIR}/assets"
        DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)
endif()
install(DIRECTORY po/ DESTINATION "${CMAKE_INSTALL_DATADIR}/project-eon/po"
    DIRECTORY_PERMISSIONS OWNER_READ OWNER_WRITE OWNER_EXECUTE GROUP_READ GROUP_EXECUTE WORLD_READ WORLD_EXECUTE)

# PO files are read directly by the launcher, so a package can otherwise carry
# a syntactically damaged or stale translation without the compiler noticing.
# Keep validation opt-in and non-generating: it writes temporary .mo probes
# only beneath the build tree and never rewrites a translator's source catalog.
find_program(EON_MSGFMT_EXECUTABLE NAMES msgfmt)
find_program(EON_MSGCMP_EXECUTABLE NAMES msgcmp)
if(EON_MSGFMT_EXECUTABLE AND EON_MSGCMP_EXECUTABLE)
    add_custom_target(l10n
        COMMAND "${CMAKE_COMMAND}"
            "-DPO_DIRECTORY=${CMAKE_CURRENT_SOURCE_DIR}/po"
            "-DOUTPUT_DIRECTORY=${CMAKE_CURRENT_BINARY_DIR}/eon-l10n"
            "-DMSGFMT_EXECUTABLE=${EON_MSGFMT_EXECUTABLE}"
            "-DMSGCMP_EXECUTABLE=${EON_MSGCMP_EXECUTABLE}"
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/verify_l10n.cmake"
        COMMENT "Validating Project Eon's 20 launcher translation catalogs")
else()
    add_custom_target(l10n
        COMMAND "${CMAKE_COMMAND}" -E echo
            "l10n validation requires gettext tools msgfmt and msgcmp"
        COMMAND "${CMAKE_COMMAND}" -E false
        COMMENT "Cannot validate Project Eon translation catalogs")
endif()

install(FILES README.md
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/project-eon")
install(FILES packaging/debian/copyright
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/project-eon"
    RENAME copyright)
install(FILES packaging/debian/changelog.Debian
    DESTINATION "${CMAKE_INSTALL_DATADIR}/doc/project-eon")
install(FILES packaging/debian/project-eon.lintian-overrides
    DESTINATION "${CMAKE_INSTALL_DATADIR}/lintian/overrides"
    RENAME project-eon)
if(UNIX AND NOT APPLE)
    install(FILES docs/project-eon.6
        DESTINATION "${CMAKE_INSTALL_DATADIR}/man/man6")
    # Debian policy expects packaged changelogs and manual pages compressed.
    # This runs only against CMake's package staging root, never user media.
    # Keep CMAKE_INSTALL_PREFIX unresolved until CPack executes the install;
    # a developer configure may use /usr/local while a DEB package stages /usr.
    install(CODE [[
execute_process(
  COMMAND gzip -9n -f
    "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/doc/project-eon/changelog.Debian"
    "$ENV{DESTDIR}${CMAKE_INSTALL_PREFIX}/share/man/man6/project-eon.6"
  RESULT_VARIABLE eon_gzip_result)
if(NOT eon_gzip_result EQUAL 0)
  message(FATAL_ERROR "Unable to compress Debian policy documentation")
endif()
]])
endif()

if(UNIX AND NOT APPLE)
    # CPack stages SDL runtime libraries built against the CI's /usr/local
    # SDL3 prefix. Rewrite that build-host search path to the package-private
    # directory and strip only staged executable/private libraries before
    # packaging. The application retains its explicit package-relative
    # RUNPATH; neither operation opens or changes user-supplied media.
    #
    # CMAKE_INSTALL_LIBDIR can be multiarch (for example
    # lib/x86_64-linux-gnu), so resolve it while configuring rather than with
    # a lib* glob that misses the staged runtime payload.
    set(EON_INSTALL_LIBDIR "${CMAKE_INSTALL_LIBDIR}")
    set(EON_INSTALL_BINDIR "${CMAKE_INSTALL_BINDIR}")
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/cmake/package_linux_runtime.cmake.in"
        "${CMAKE_CURRENT_BINARY_DIR}/package_linux_runtime.cmake"
        @ONLY)
    install(SCRIPT "${CMAKE_CURRENT_BINARY_DIR}/package_linux_runtime.cmake")
endif()

set(CPACK_PACKAGE_NAME "project-eon")
set(CPACK_PACKAGE_VENDOR "Project Eon contributors")
set(CPACK_PACKAGE_CONTACT "https://github.com/yeager/project-eon")
set(CPACK_PACKAGE_DESCRIPTION_SUMMARY
    "SDL3 re-implementation project for Millennium 2.2 and Deuteros")
set(CPACK_RESOURCE_FILE_LICENSE "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE")
# Project Eon ships a preservation runtime but no game data.  Debian's
# archive policy rightfully rejects an empty ``games`` package, so classify
# the standalone media-inspection/launcher utility under ``utils`` while the
# desktop entry may still advertise its Game/Simulation category.
set(CPACK_DEBIAN_PACKAGE_SECTION "utils")
set(CPACK_DEBIAN_PACKAGE_MAINTAINER
    "Daniel Nylander <1206564+yeager@users.noreply.github.com>")
set(CPACK_DEBIAN_PACKAGE_HOMEPAGE "https://github.com/yeager/project-eon")
set(CPACK_DEBIAN_PACKAGE_DESCRIPTION
    "Preservation-first SDL3 launcher for Millennium 2.2 and Deuteros.\n It reads user-supplied original media in place.\n It never distributes game data.")
set(CPACK_DEBIAN_PACKAGE_RELEASE "1")
set(CPACK_DEBIAN_FILE_NAME DEB-DEFAULT)
# DEB/RPM artifacts install below /usr, independent of the developer's local
# CMAKE_INSTALL_PREFIX.  SDL3, SDL_image, and SDL_ttf are private payload
# libraries in that directory; tell dpkg-shlibdeps where to find them so it
# does not replace them with a host libsdl3 dependency.  It can then generate
# the real system-library dependencies required by a fresh installation.
set(CPACK_PACKAGING_INSTALL_PREFIX "/usr")
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS ON)
set(CPACK_DEBIAN_PACKAGE_SHLIBDEPS_PRIVATE_DIRS
    "${CPACK_PACKAGING_INSTALL_PREFIX}/${CMAKE_INSTALL_LIBDIR}/project-eon")
set(CPACK_RPM_PACKAGE_LICENSE "MIT")
set(CPACK_RPM_PACKAGE_GROUP "Amusements/Games")
set(CPACK_RPM_PACKAGE_URL "https://github.com/yeager/project-eon")
set(CPACK_RPM_PACKAGE_DESCRIPTION
    "Preservation-first SDL3 launcher for Millennium 2.2 and Deuteros.\nProject Eon reads user-supplied original media in place.\nNo commercial game data is included in this package.")
set(CPACK_RPM_PACKAGE_RELEASE "1")
set(CPACK_RPM_FILE_NAME RPM-DEFAULT)
# Select a deterministic RPM payload compressor independently of the staged
# .gz manual page. The package policy gate verifies the manual member itself;
# packaging/rpmlint.toml declares that format to rpmlint rather than relying
# on its distribution-agnostic bz2 default.
set(CPACK_RPM_COMPRESSION_TYPE "gzip")
# These standard filesystem paths are owned by the distribution filesystem
# package.  CPack must list Project Eon's children without claiming the parent
# directories themselves.
set(CPACK_RPM_EXCLUDE_FROM_AUTO_FILELIST_ADDITION
    "/usr/share/icons"
    "/usr/share/man"
    "/usr/share/man/man6")
if(UNIX AND NOT APPLE)
    set(CPACK_PROJECT_CONFIG_FILE "${CMAKE_CURRENT_SOURCE_DIR}/cmake/cpack_linux_runtime.cmake")
endif()
include(CPack)
