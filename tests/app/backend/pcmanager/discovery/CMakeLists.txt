add_unit_test(test_throttle test_throttle.c)

add_executable(test_discovery_lifecycle
        test_discovery_lifecycle.c
        ${CMAKE_SOURCE_DIR}/src/app/backend/pcmanager/discovery/discovery.c)
target_include_directories(test_discovery_lifecycle PRIVATE
        ${CMAKE_SOURCE_DIR}/src/app
        ${CMAKE_SOURCE_DIR}/third_party/commons
        ${CMAKE_SOURCE_DIR}/third_party/commons/util/logging
        ${CMAKE_SOURCE_DIR}/third_party/commons/net/sockaddr
        ${SDL2_INCLUDE_DIRS})
target_link_libraries(test_discovery_lifecycle PRIVATE unity ${SDL2_LIBRARIES} Threads::Threads)
add_test(NAME test_discovery_lifecycle COMMAND test_discovery_lifecycle)
