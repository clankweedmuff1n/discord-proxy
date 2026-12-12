add_library(version SHARED
        domain/proxy/proxy_endpoint.cpp
        domain/socket/socket_state.cpp

        application/proxy_service.cpp
        application/udp_relay_service.cpp

        infrastructure/config/config.cpp
        infrastructure/logging/log.cpp
        infrastructure/protocols/socks5/socks5.cpp
        infrastructure/protocols/socks5/http_auth.cpp
        infrastructure/protocols/quic/quic_fake.cpp
        infrastructure/protocols/udp/udp_bypass.cpp

        platform/hooks/hooks.cpp
        platform/hooks/internet_settings.cpp
        platform/version_proxy/version_proxy.cpp
        platform/version_proxy/version.def
        platform/entry/bootstrap.cpp
        platform/entry/dllmain.cpp

        targets/discord/discord.cpp
)

target_include_directories(version PRIVATE
        "${CMAKE_CURRENT_SOURCE_DIR}"
)

target_link_libraries(version PRIVATE
        minhook
        ws2_32 crypt32 bcrypt
)

set_target_properties(version PROPERTIES
        OUTPUT_NAME "version"
        PREFIX ""
        SUFFIX ".dll"
)

add_custom_command(TARGET version POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_SOURCE_DIR}/dist/discord-proxy.ini
        $<TARGET_FILE_DIR:version>/discord-proxy.ini
)
