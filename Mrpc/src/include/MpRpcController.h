#pragma once
#include <google/protobuf/service.h>


//重写一个控制类

class MprRpcController:public google::protobuf::RpcController{
public:
    MprRpcController();
    ~MprRpcController();

    void Reset();//重置
    bool Failed()const;//判断rpc在调用过程中是否出错
    std::string ErrorText() const;//返回出错原因
    void SetFailed(const std::string& reason);//设置出错


    //暂时不用实现
    void StartCancel();
    bool IsCanceled() const;
    void NotifyOnCancel(google::protobuf::Closure* callback);

private:
    bool failed_;
    std::string err_msg;
};