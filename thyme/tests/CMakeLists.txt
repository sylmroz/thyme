set(CMAKE_CXX_SCAN_FOR_MODULES ON)
set(CMAKE_CXX_MODULE_STD 1)

find_package(ut CONFIG REQUIRED)

add_executable(unit_test unit_test.cpp)
target_link_libraries(unit_test PUBLIC Boost::ut thyme)

add_executable(render_graph_test render_graph_test.cpp)
target_link_libraries(render_graph_test PUBLIC Boost::ut thyme)