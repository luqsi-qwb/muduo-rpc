#pragma once
//将缓冲区进行封装
#include <cstddef>
#include <vector>
#include <string>

class Buffer {
public:
    static const size_t kCheapPrepend = 8; //预留空间
    static const size_t kInitialSize = 1024; //初始大小

    explicit Buffer(std::size_t initialSize = kInitialSize):buffer_(kCheapPrepend + initialSize),
    readerIndex_(kCheapPrepend),
    writerIndex_(kCheapPrepend)
    {
    }
    ~Buffer();

    size_t readableBytes()const{return writerIndex_-readerIndex_;} //可读的字节数
    size_t writeableBytes()const{return buffer_.size()-writerIndex_;} //可写的字节数
    size_t prependableBytes()const{return readerIndex_;}

    const char* peek()const{return begin()+readerIndex_;} //返回可读数据的起始位置

    void retrieve(size_t len){ //读取len字节
        if(len<readableBytes()){
            readerIndex_ += len;
        }else{
            retrieveAll();
        }
    }

    void retrieveAll(){//读取全部数据
        readerIndex_ = kCheapPrepend;
        writerIndex_ = kCheapPrepend;
    }

    std::string retrieveAllAsString(){//读取全部数据，并转换成string
        return retrieveAsString(readableBytes());
    }

    std::string retrieveAsString(std::size_t len){
        std::string result(peek(),len);
        retrieve(len);
        return result;
    }

    void append(const char* data,size_t len){ //添加数据
        ensureWriteableBytes(len);
        std::copy(data,data+len,begin()+writerIndex_);
        writerIndex_ += len;
    }

    void ensureWriteableBytes(size_t len){ //确保缓冲区有len字节的可写空间
        if(writeableBytes()<len){
            makeSpace(len);
        }
    }

    char* beginWrite(){return begin()+writerIndex_;} //返回可写数据的起始位置
    const char* beginWrite()const{return begin()+writerIndex_;}

    size_t readFd(int fd,int* savedErrno); //从fd上读取数据
    size_t writeFd(int fd,int* savedErrno); //向fd上写数据

private:

    char* begin(){return &*buffer_.begin();} //返回缓冲区的起始地址
    const char* begin()const{return &*buffer_.begin();}

    void makeSpace(size_t len){//扩展用户区
        if(writeableBytes()+prependableBytes()<len+kCheapPrepend){//容量不够进行扩容
            buffer_.resize(writeableBytes()+len);
        }else{//容量还够，将数据前移
            size_t readable = readableBytes();
            std::copy(begin()+readableBytes(),begin()+writerIndex_,begin()+kCheapPrepend);
            readerIndex_ = kCheapPrepend;
            writerIndex_ = readerIndex_ + readable;

        }

    }

  std::vector<char> buffer_;
  std::size_t readerIndex_;//已读位置
  std::size_t writerIndex_;//已写位置
};