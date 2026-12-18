# 编写一个总的cmake构建规则,针对各个子服务进行构建
#   1. 针对系统的中的公共代码进行编译并打包成库,提供给各个子服务使用(避免了每个子服务都需要将公共代码编译一遍的时间消耗)
#   2. 在针对各个子服务进行各自程序的编译

cmake_minimum_required(VERSION 3.1.3)
project(videoplayer VERSION 1.0)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -std=c++17")

set(odb_file ${CMAKE_CURRENT_SOURCE_DIR}/data/data.h)
file(GLOB proto_files CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/proto/*.proto)

# 生成 protobuf 代码：仅在 .proto 文件发生变化时重新生成
set(proto_srcs)
foreach(proto_file ${proto_files})
    get_filename_component(proto_name ${proto_file} NAME_WE)
    list(APPEND proto_srcs ${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.cc)
endforeach()
add_custom_command(
    OUTPUT ${proto_srcs}
    COMMAND protoc --experimental_allow_proto3_optional -I ${CMAKE_CURRENT_SOURCE_DIR}/proto --cpp_out=${CMAKE_CURRENT_BINARY_DIR} ${proto_files}
    DEPENDS ${proto_files}
    COMMENT "生成 protobuf 代码"
    VERBATIM)

# 生成 ODB 代码：仅在 data.h 发生变化时重新生成
set(odb_srcs ${CMAKE_CURRENT_BINARY_DIR}/data-odb.cxx)
add_custom_command(
    OUTPUT ${odb_srcs}
        ${CMAKE_CURRENT_BINARY_DIR}/data-odb.hxx
        ${CMAKE_CURRENT_BINARY_DIR}/data-odb.ixx
    COMMAND odb -d mysql --std c++17 --generate-query --generate-schema --profile boost/date-time ${odb_file}
    DEPENDS ${odb_file}
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}
    COMMENT "生成 ODB 代码"
    VERBATIM)

file(GLOB_RECURSE common_files 
    ${CMAKE_CURRENT_SOURCE_DIR}/data/*.cc  
    ${CMAKE_CURRENT_SOURCE_DIR}/common/*.cc)
list(APPEND common_files ${proto_srcs} ${odb_srcs})

# 源码中以 <common/xxx.h>、<data/xxx.h> 的形式包含，需要把 server 根目录加入头文件搜索路径
include_directories(${CMAKE_CURRENT_SOURCE_DIR})
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/common)
include_directories(${CMAKE_CURRENT_SOURCE_DIR}/data)
include_directories(${CMAKE_CURRENT_BINARY_DIR})

# 设定要生成的库目标
add_library(${PROJECT_NAME} STATIC ${common_files})
set_target_properties(${PROJECT_NAME} PROPERTIES ARCHIVE_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/lib)
target_link_libraries(${PROJECT_NAME} PRIVATE microservice_scaffold::microservice_scaffold)
# 驱动代码生成，保证子服务编译前 .pb.h / data-odb.hxx 已生成
add_custom_target(generate_code DEPENDS ${proto_srcs} ${odb_srcs})
# 依赖检查
find_package(microservice_scaffold REQUIRED)
# 设置链接库路径
link_directories(${CMAKE_CURRENT_BINARY_DIR}/lib)

# 设置安装前缀，必须在 add_subdirectory 之前设置，否则子目录的 install 规则会使用默认的 /usr/local
set(CMAKE_INSTALL_PREFIX ${CMAKE_CURRENT_BINARY_DIR})

# 添加嵌套CMake子目录
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/svc_file)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/svc_user)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/svc_video)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/svc_transcode)
add_subdirectory(${CMAKE_CURRENT_SOURCE_DIR}/svc_gateway)
install(FILES ${CMAKE_CURRENT_SOURCE_DIR}/global.conf DESTINATION bin)
