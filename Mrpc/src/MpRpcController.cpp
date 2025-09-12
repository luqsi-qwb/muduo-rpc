#include "MpRpcController.h"


MprRpcController::MprRpcController(){
    failed_ = false;
    err_msg = "";
}

MprRpcController::~MprRpcController(){

}

void MprRpcController::Reset(){
    failed_ = false;
    err_msg = "";
}

bool MprRpcController::Failed()const{
    return failed_;
}

std::string MprRpcController::ErrorText()const{
    return err_msg;
}

void MprRpcController::SetFailed(const std::string &reason){
    failed_ = true;
    err_msg = reason;
}

void MprRpcController::StartCancel(){

}

bool MprRpcController::IsCanceled()const{
    return true;
}

void MprRpcController::NotifyOnCancel(google::protobuf::Closure *callback){

}