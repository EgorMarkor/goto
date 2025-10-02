find_package(Qt6Core REQUIRED)

get_target_property(_qmake_executable Qt::qmake IMPORTED_LOCATION)
get_filename_component(_qt_bin_dir "${_qmake_executable}" DIRECTORY)

find_program(WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${_qt_bin_dir}")
if(WIN32 AND NOT WINDEPLOYQT_EXECUTABLE)
    message(FATAL_ERROR "windeployqt not found")
endif()

#function(windeployqt target bindir qmldir)
function(windeployqt target)
    add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E
            env PATH="${_qt_bin_dir}" "${WINDEPLOYQT_EXECUTABLE}"
            --verbose 2
            --compiler-runtime
#            --dir "${bindir}"
#            --qmldir "${qmldir}"
            --multimedia
            --websockets
            --opengl
            \"$<TARGET_FILE:${target}>\"
            COMMENT "Deploying Qt..."
    )

    # Then, deploy again in to separate directory for install to pick up
    add_custom_command(TARGET ${target} POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E
            env PATH="${_qt_bin_dir}" "${WINDEPLOYQT_EXECUTABLE}"
            --verbose 1
            --compiler-runtime
#            --dir "${bindir}/winqt"
#            --qmldir "${qmldir}"
            --multimedia
            --websockets
            --opengl
            \"$<TARGET_FILE:${target}>\"
            COMMENT "Deploying Qt..."
    )

    install(DIRECTORY "${bindir}/winqt/" DESTINATION .)
endfunction()

mark_as_advanced(WINDEPLOYQT_EXECUTABLE)