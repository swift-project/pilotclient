# SPDX-FileCopyrightText: Copyright (C) swift Project Community / Contributors
# SPDX-License-Identifier: GPL-3.0-or-later OR LicenseRef-swift-pilot-client-1

set(FSXCOMMON_SOURCES
        simconnectsymbols.cpp
        simconnectsymbols.h
        fsxsettingscomponent.cpp
        fsxsettingscomponent.h
        fsxsettingscomponent.ui
        simconnectdatadefinition.cpp
        simconnectdatadefinition.h
        simconnectobject.cpp
        simconnectobject.h
        simconnectsettingscomponent.cpp
        simconnectsettingscomponent.h
        simconnectsettingscomponent.ui
        simconnectwindows.h
        simulatorfsxcommon.cpp
        simulatorfsxcommon.h
        simulatorfsxconfigwindow.cpp
        simulatorfsxconfigwindow.h
        simulatorfsxconfigwindow.ui
        simulatorfsxsimconnectproc.cpp
)
# Creates a dedicated 'fsxcommon' target library for a specific SimConnect SDK interface target,
# ensuring that each plugin (P3D/MSFS/MSFS2024) is compiled against the appropriate SimConnect.h.
function(add_fsxcommon_variant TARGET_NAME SIMCONNECT_INTERFACE SIMULATOR_COMPILE_DEFINITION)
    add_library(${TARGET_NAME} STATIC ${FSXCOMMON_SOURCES})

    target_link_libraries(${TARGET_NAME}
            PUBLIC
                Qt::Core
                misc
                Qt::Widgets
                ${SIMCONNECT_INTERFACE}
            PRIVATE
                gui
                fscommon
                config
    )

    force_asserts(${TARGET_NAME})
    target_compile_definitions(${TARGET_NAME} PUBLIC ${SIMULATOR_COMPILE_DEFINITION})

    install(TARGETS ${TARGET_NAME}
            LIBRARY DESTINATION bin
            RUNTIME DESTINATION bin
    )
endfunction()

if(SWIFT_BUILD_P3D_PLUGIN)
    add_fsxcommon_variant(fsxcommon_p3d externals_simconnect_p3d SWIFT_BUILD_P3D_PLUGIN)
endif()

if(SWIFT_BUILD_MSFS_PLUGIN)
    add_fsxcommon_variant(fsxcommon_msfs externals_simconnect_msfs SWIFT_BUILD_MSFS_PLUGIN)
endif()

if(SWIFT_BUILD_MSFS2024_PLUGIN)
    add_fsxcommon_variant(fsxcommon_msfs2024 externals_simconnect_msfs2024 SWIFT_BUILD_MSFS2024_PLUGIN)
endif()
