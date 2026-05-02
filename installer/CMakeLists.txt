set(EMBED_DLL "${CMAKE_CURRENT_BINARY_DIR}/embedded_version.dll")

add_custom_command(
    OUTPUT  "${EMBED_DLL}"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:version>" "${EMBED_DLL}"
    DEPENDS version
)

set(BIN_SOURCE_DIR "${CMAKE_SOURCE_DIR}/dist/bin")
set(EMBED_BINS
    quic_initial_www_google_com.bin
    quic_initial_dbankcloud_ru.bin
    stun.bin
)
set(EMBED_BIN_OUTPUTS "")
foreach(bin ${EMBED_BINS})
    set(out "${CMAKE_CURRENT_BINARY_DIR}/${bin}")
    add_custom_command(
        OUTPUT  "${out}"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "${BIN_SOURCE_DIR}/${bin}" "${out}"
        DEPENDS "${BIN_SOURCE_DIR}/${bin}"
    )
    list(APPEND EMBED_BIN_OUTPUTS "${out}")
endforeach()

add_custom_target(installer_embed_dll DEPENDS "${EMBED_DLL}" ${EMBED_BIN_OUTPUTS})

add_executable(discord-proxy-installer WIN32
    src/main.cpp
    src/install.cpp
    src/installer.rc
)

target_include_directories(discord-proxy-installer PRIVATE
    src
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_CURRENT_BINARY_DIR}"
)

target_link_libraries(discord-proxy-installer PRIVATE
    comctl32 shell32 ole32 shlwapi
)

add_dependencies(discord-proxy-installer installer_embed_dll)

set_target_properties(discord-proxy-installer PROPERTIES
    OUTPUT_NAME "discord-proxy-installer"
)