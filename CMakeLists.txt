find_package(Qt6 REQUIRED COMPONENTS Widgets)

add_executable(lab1 main.cpp include/BinarySearchTree.h include/BinarySearchTreeUI.h)
target_link_libraries(lab1 PRIVATE Qt6::Widgets)

add_executable(lab1_tests tests.cpp)
add_executable(lab1_benchmark benchmark.cpp)

foreach(target lab1 lab1_tests lab1_benchmark)
    set_target_properties(${target} PROPERTIES CXX_STANDARD 17 CXX_STANDARD_REQUIRED ON CXX_EXTENSIONS OFF)
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic)
endforeach()

add_test(NAME bst_tests COMMAND lab1_tests)
