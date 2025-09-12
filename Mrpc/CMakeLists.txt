cmake_minimum_required(VERSION 3.0)
project(mprpc)

# 确保 clangd 知道如何编译你的文件
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)


set(CMAKE_CXX_STANDARD 17)
#生成debug版本
set(CMAKE_BUILD_TYPE "Debug")

#设置项目可执行输出路径
set(EXECUTABLE_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/bin)

#设置库文件输出路径
set(LIBRARY_OUTPUT_PATH ${PROJECT_SOURCE_DIR}/lib)

#设置项目编译时搜索头文件的路径
include_directories(${PROJECT_SOURCE_DIR}/src/include)
include_directories(${PROJECT_SOURCE_DIR}/example)
#设置项目编译时搜索库文件的路径
link_directories(${PROJECT_SOURCE_DIR}/lib)

#添加子目录
add_subdirectory(src)
add_subdirectory(example)