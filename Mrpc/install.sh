#!/bin/bash

#一键生成文件

# 进入Mrpc目录
cd "$(dirname "$0")"

# 检查是否存在build目录
if [ ! -d "build" ]; then
    echo "创建build目录..."
    mkdir build
else
    echo "清理build目录..."
    rm -rf build/*
fi

# 进入build目录
cd build

# 执行cmake和make
echo "执行cmake .."
cmake ..

echo "执行make"
make

# 检查make是否成功
if [ $? -eq 0 ]; then
    echo "编译成功"
    
    # 复制src/include到lib目录下
    echo "复制src/include到lib目录..."
    cp -r ../src/include ../lib/
    
    echo "构建完成！"
else
    echo "编译失败"
    exit 1
fi