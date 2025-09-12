set(SRC_LIST mprpcapplication.cpp rpcprovider.cpp rpcconfig.cpp
    rpcchannel.cpp rpcheader.pb.cc MpRpcController.cpp logger.cpp zookeeperutil.cpp)

add_library(mprpc ${SRC_LIST})

target_link_libraries(mprpc muduo_net muduo_base pthread zookeeper_mt)