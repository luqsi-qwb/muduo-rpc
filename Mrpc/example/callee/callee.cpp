#include "user.pb.h"
#include "mprpcapplication.h"
#include <string>
using namespace user;
// rpc的服务端

class UserService : public user::UserServiceRpc {
  void Login(google::protobuf::RpcController *controller,
             const ::user::LoginRequest *request,
             ::user::LoginResponse *response,
             ::google::protobuf::Closure *done) {
    std::string name = request->username();
    std::string pwd = request->password();
    std::cout << "name: " << name << " pwd: " << pwd << std::endl;
    if (name == "zhangsan" && pwd == "123456") {
        std::cout<<"test2"<<std::endl;
        response->mutable_result()->set_code(0);
        response->mutable_result()->set_message("登录成功");
        response->set_success(true);
        std::cout<<"test1"<<std::endl;
    } else {
        response->mutable_result()->set_code(1);
        response->mutable_result()->set_message("登录失败");
        response->set_success(false);
    }

    //执行回调操作，将内容进行序列化，通过网络发送
    done->Run();
    return;
  }
};

int main(int argc, char **argv) {
    //读取配置信息
    MprpcApplication::Init(argc, argv);

    //创建一个网络服务对象
    RpcProvider provider;
    //注册服务
    provider.NotifyService(new UserService());
    //开启服务端
    provider.run();

}