SET(MODULE_FILES
        deletion_scheduler.cppm
        driver.cppm
        renderer.cppm
        texture_manager.cppm
        viewport.cppm
)

set(SRC_FILES
        deletion_scheduler.cpp
        renderer.cpp
        texture_manager.cpp
)

target_sources(${PROJECT_NAME}
        PUBLIC FILE_SET thyme_render_system TYPE CXX_MODULES FILES ${MODULE_FILES}
        PRIVATE ${SRC_FILES}
)

add_subdirectory(vulkan)
add_subdirectory(passes)
add_subdirectory(rg)