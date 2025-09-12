set(SRC_LIST callee.cpp ../user.pb.cc)

#生成可执行文件
add_executable(callee ${SRC_LIST})

target_link_libraries(callee mprpc protobuf)
