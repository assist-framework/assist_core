
add_subdirectory(ros2_flow)

add_subdirectory(ros2_flow_gui)

if (NOT DEFINED BUILD_FLOW_GL OR ${BUILD_FLOW_GL})
    add_subdirectory(ros2_flow_gl)
endif()

if (NOT DEFINED BUILD_FLOW_QT OR ${BUILD_FLOW_QT})
    add_subdirectory(ros2_flow_qt)
endif()
