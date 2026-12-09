cmake_minimum_required(VERSION 3.1.3)
project(test VERSION 1.0)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -std=c++17")

set(server_dir ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(data_dir ${server_dir}/data)
set(build_dir ${server_dir}/build)
set(common_lib ${build_dir}/lib/libvideoplayer.a)
set(svc_video_dir ${server_dir}/svc_video)

# 公共静态库必须先由 server/build 构建出来
if(NOT EXISTS ${common_lib})
  message(FATAL_ERROR "未找到公共静态库 ${common_lib}，请先执行: cd ${server_dir}/build && cmake .. && make")
endif()

# 测试源码：测试源文件 + VideoCountData 实现 + svc_video 的缓存同步(CacheDelete)
file(GLOB src_file ${CMAKE_CURRENT_SOURCE_DIR}/*.cc)
list(APPEND src_file ${data_dir}/video_count.cc)
list(APPEND src_file ${svc_video_dir}/source/svc_sync.cc)
add_executable(${PROJECT_NAME} ${src_file})

# 头文件路径：生成代码目录、data 目录、server 根目录(用于 <common/xxx.h>)
include_directories(${build_dir} ${data_dir} ${server_dir})

# 先链接公共静态库，保证链接顺序：静态库在前，其依赖库在后
target_link_libraries(${PROJECT_NAME} PRIVATE ${common_lib})

# 依赖检查（会自动补全 odb/brpc/protobuf/redis++ 等传递依赖，追加在静态库之后）
find_package(microservice_scaffold REQUIRED)

# 脚手架库本身也需要显式链接（它属于第三方静态库）
target_link_libraries(${PROJECT_NAME} PRIVATE microservice_scaffold::microservice_scaffold)
