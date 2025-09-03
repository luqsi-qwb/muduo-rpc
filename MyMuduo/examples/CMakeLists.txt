# 设置最低 CMake 版本要求
cmake_minimum_required(VERSION 3.10)
project(testmuduo)

# 设置 C++ 标准为 C++11
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# 设置调试信息以及启动c11语言标准
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -O0 -std=c++11")

# 添加可执行文件目标
add_executable(test testMymuduo.cpp)

# 链接 MyMuduo 库
# 因为库已经安装到 /usr/lib，链接器可以自动找到它
# -lmymuduo
target_link_libraries(test PRIVATE mymuduo)

# 如果需要，可以显式指定头文件和库文件目录，但通常安装到标准路径后就不需要了
# include_directories(/usr/include/MyMuduo)
# link_directories(/usr/lib)