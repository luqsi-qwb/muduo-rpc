#include<iostream>
#include "MpRpcController.h"
#include "user.pb.h"
#include "mprpcapplication.h"

//客户端
//rpc方法的客户端的使用

int main(int argc, char **argv){

    //初始化一下
    MprpcApplication::GetInstance().Init(argc,argv);


    user::LoginResponse response;
    user::LoginRequest request;

    request.set_username("zhangsan");
    request.set_password("123456");


    //需要接收一个RpcChnnel，当使用login方法的使用，底层调用的是RpcChnnel的CallMethed方法
    user::UserServiceRpc_Stub stub(new MpRpcChannel());

    MprRpcController controller;

    stub.Login(&controller, &request, &response, nullptr);

    if(controller.Failed()){
        std::cout<<controller.ErrorText();
        return 0;
    }

    //函数反应完毕
    user::ResultCode* result = response.mutable_result();

    if(response.success()){
        std::cout<<"登录成功"<<std::endl;
        std::cout<<result->code()<<"————————————————————"<<result->message()<<std::endl;
    }
    else{
        std::cout<<"登录失败"<<std::endl;
        std::cout<<result->code()<<"————————————————————"<<result->message()<<std::endl;
    }
} 