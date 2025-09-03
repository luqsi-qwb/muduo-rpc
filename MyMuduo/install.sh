#!/bin/bash
#
# 这是一个用于编译和安装 MyMuduo 库的一键式脚本。
# 它会自动处理编译、拷贝头文件和库文件到系统目录，并更新链接器缓存。
#

# set -e: 确保脚本中任何命令执行失败时，脚本会立即停止，防止后续错误。
set -e

# --- 步骤 1: 编译项目 ---
echo "=== [1/4] 开始编译项目... ==="

# 创建 build 目录（如果不存在）
mkdir -p build

# 进入 build 目录
cd build

# 运行 CMake 来配置项目，并指定使用 Ninja 作为构建系统
cmake .. -G Ninja

# 运行 Ninja 来执行编译
ninja

# 返回到项目根目录
cd ..

echo "=== 项目编译成功！==="
echo ""


# --- 步骤 2: 安装头文件 ---
echo "=== [2/4] 开始安装头文件... ==="

# 定义头文件安装路径
INSTALL_INCLUDE_DIR="/usr/include/MyMuduo"

# 检查目录是否存在，如果不存在，则使用 sudo 创建
# 这里修正了 user -> usr 的常见拼写错误
if [ ! -d "$INSTALL_INCLUDE_DIR" ]; then
    echo "创建头文件目录: $INSTALL_INCLUDE_DIR"
    sudo mkdir -p "$INSTALL_INCLUDE_DIR"
else
    echo "头文件目录已存在，将进行覆盖安装。"
fi

# 使用 sudo 权限拷贝所有 .h 头文件
sudo cp include/*.h "$INSTALL_INCLUDE_DIR/"

echo "=== 头文件安装成功！ -> $INSTALL_INCLUDE_DIR ==="
echo ""


# --- 步骤 3: 安装库文件 ---
echo "=== [3/4] 开始安装库文件... ==="

# 定义要安装的库文件路径
LIB_FILE="lib/libmymuduo.so"

# 检查库文件是否已成功生成
if [ ! -f "$LIB_FILE" ]; then
    echo "错误：库文件 $LIB_FILE 未找到！请检查编译过程是否出错。"
    exit 1
fi

# 使用 sudo 权限拷贝 .so 动态库到标准库路径
sudo cp "$LIB_FILE" /usr/lib/

echo "=== 库文件安装成功！ -> /usr/lib/libmymuduo.so ==="
echo ""


# --- 步骤 4: 更新动态链接器缓存 ---
echo "=== [4/4] 更新系统动态链接器缓存... ==="

# 运行 ldconfig 使系统能够找到新的动态库
sudo ldconfig

echo "=== 所有步骤已完成！MyMuduo 库已成功安装。 ==="
