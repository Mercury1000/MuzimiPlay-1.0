# 1. 声明cmake所需版本
cmake_minimum_required(VERSION 3.1.3)
# 2. 设置工程项目名称（内部会生成一系列的内置变量）
project(transcode_server VERSION 1.0)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -std=c++17")
set(data_dir ${CMAKE_CURRENT_SOURCE_DIR}/../data)
set(common_dir ${CMAKE_CURRENT_SOURCE_DIR}/../common)

# 添加生成目标(可执行程序)
file(GLOB_RECURSE src_files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/source/*.cc)
add_executable(${PROJECT_NAME}  ${src_files})
add_dependencies(${PROJECT_NAME} generate_code)

# 5. 头文件路径设置
include_directories(${CMAKE_CURRENT_BINARY_DIR} ${data_dir})
include_directories(${CMAKE_CURRENT_BINARY_DIR} ${common_dir})
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# 6. 依赖检查（依赖库的查找以及链接选项的添加）
find_package(microservice_scaffold REQUIRED)
# 7. 设置链接库
target_link_libraries(${PROJECT_NAME} PRIVATE microservice_scaffold::microservice_scaffold videoplayer)
INSTALL(TARGETS ${PROJECT_NAME} DESTINATION bin)