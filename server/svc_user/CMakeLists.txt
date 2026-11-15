# 1. 声明cmake所需版本
cmake_minimum_required(VERSION 3.1.3)
# 2. 设置工程项目名称（内部会生成一系列的内置变量）
project(user VERSION 1.0)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")
set(data_dir ${CMAKE_CURRENT_SOURCE_DIR}/../data)
set(proto_dir ${CMAKE_CURRENT_SOURCE_DIR}/../proto)
set(odb_files ${data_dir}/data.h)
file(GLOB_RECURSE proto_files ${proto_dir}/*.proto)

# 4. 生成代码：odb 生成 ORM 代码，protoc 生成 protobuf 代码
set(odb_srcs ${CMAKE_CURRENT_BINARY_DIR}/data-odb.cxx)
set(odb_outs
  ${CMAKE_CURRENT_BINARY_DIR}/data-odb.hxx
  ${CMAKE_CURRENT_BINARY_DIR}/data-odb.ixx
  ${CMAKE_CURRENT_BINARY_DIR}/data-odb.cxx
  ${CMAKE_CURRENT_BINARY_DIR}/data.sql
)
set(proto_srcs)
set(proto_outs)
foreach(proto_file ${proto_files})
  get_filename_component(proto_name ${proto_file} NAME_WE)
  list(APPEND proto_srcs ${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.cc)
  list(APPEND proto_outs
    ${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.cc
    ${CMAKE_CURRENT_BINARY_DIR}/${proto_name}.pb.h
  )
endforeach()

add_custom_command(
  OUTPUT ${odb_outs}
  COMMAND odb -d mysql --std c++17 --generate-query --generate-schema --profile boost/date-time ${odb_files}
  DEPENDS ${odb_files}
  COMMENT "Generating ODB code from data.h"
  VERBATIM
)
add_custom_command(
  OUTPUT ${proto_outs}
  COMMAND protoc --experimental_allow_proto3_optional -I ${proto_dir} --cpp_out=${CMAKE_CURRENT_BINARY_DIR} ${proto_files}
  DEPENDS ${proto_files}
  COMMENT "Generating protobuf code"
  VERBATIM
)
# 确保生成步骤先于所有源码编译执行
add_custom_target(generate_code DEPENDS ${odb_outs} ${proto_outs})

# 添加生成目标(可执行程序)
file(GLOB_RECURSE data_files ${data_dir}/*.cc)
file(GLOB src_file ${CMAKE_CURRENT_SOURCE_DIR}/source/*.cc)
add_executable(${PROJECT_NAME} ${data_files} ${src_file} ${odb_srcs} ${proto_srcs})
add_dependencies(${PROJECT_NAME} generate_code)

# 客户端可执行程序（与服务端共用生成的 protobuf 代码）
#file(GLOB client_files ${CMAKE_CURRENT_SOURCE_DIR}/client/*.cc)
#add_executable(${PROJECT_NAME}_client ${client_files} ${proto_srcs})
#add_dependencies(${PROJECT_NAME}_client generate_code)

# 5. 头文件路径设置
include_directories(${CMAKE_CURRENT_BINARY_DIR} ${data_dir} ${CMAKE_CURRENT_SOURCE_DIR}/source ${CMAKE_CURRENT_SOURCE_DIR}/..)
# 6. 依赖检查（依赖库的查找以及链接选项的添加）
find_package(microservice_scaffold REQUIRED)
# 7. 设置链接库
target_link_libraries(${PROJECT_NAME} PRIVATE microservice_scaffold::microservice_scaffold)
#target_link_libraries(${PROJECT_NAME}_client PRIVATE microservice_scaffold::microservice_scaffold)
