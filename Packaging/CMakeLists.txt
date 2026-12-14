# Optional second step. Build only after CTest has obtained moduleinfo.json
# from the new module using Steinberg's tool.
set(nv_setup_dir "${CMAKE_CURRENT_BINARY_DIR}")
set(nv_metadata "${nv_bundle}/Contents/Resources/moduleinfo.json")
set(nv_payload "${nv_setup_dir}/Payload.h" "${nv_setup_dir}/Payload.rc")
file(GLOB nv_notices CONFIGURE_DEPENDS "${PROJECT_SOURCE_DIR}/ThirdParty/Licenses/*.txt")
add_custom_command(OUTPUT ${nv_payload}
    COMMAND "${CMAKE_COMMAND}" "-DROOT=${PROJECT_SOURCE_DIR}" "-DOUT=${nv_setup_dir}"
        "-DMODULE=$<TARGET_FILE:NeoVoxPro>" "-DMETADATA=${nv_metadata}"
        "-DVERSION=${PROJECT_VERSION}" -P "${CMAKE_CURRENT_SOURCE_DIR}/Payload.cmake"
    DEPENDS NeoVoxPro "${nv_metadata}" Payload.cmake Setup.manifest
        "${PROJECT_SOURCE_DIR}/THIRD_PARTY_LICENSES.md"
        "${PROJECT_SOURCE_DIR}/Tests/Training/ATTRIBUTION.txt" ${nv_notices}
    VERBATIM)
add_executable(NeoVoxSetup WIN32 EXCLUDE_FROM_ALL Setup.cpp ${nv_payload})
target_include_directories(NeoVoxSetup PRIVATE "${nv_setup_dir}")
target_compile_definitions(NeoVoxSetup PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN
    UNICODE _UNICODE _WIN32_WINNT=0x0A00)
target_link_libraries(NeoVoxSetup PRIVATE bcrypt user32 shell32 ole32 uuid)
set_target_properties(NeoVoxSetup PROPERTIES OUTPUT_NAME "NeoVox-Pro-Setup-x64"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/Installer/$<0:>")
if(MINGW)
    target_link_options(NeoVoxSetup PRIVATE -municode -s)
    target_compile_options(NeoVoxSetup PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:-Wall;-Wextra;-Wpedantic>")
elseif(MSVC)
    # Use the same asInvoker manifest as in the MinGW resource.
    target_link_options(NeoVoxSetup PRIVATE /MANIFEST:NO)
endif()
