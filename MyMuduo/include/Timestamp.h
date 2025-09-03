#pragma once
//封装了一下时间

#include <cstdint>
#include <string>
#include <time.h>

class Timestamp{
public:
    Timestamp()
        : microSecondsSinceEpoch_(0)
    {}
    explicit Timestamp(int64_t microSecondsSinceEpoch)
        : microSecondsSinceEpoch_(microSecondsSinceEpoch)
    {}

    static Timestamp now(){
        return Timestamp(::time(NULL));
    }
    
    std::string toString() const{
        return std::to_string(microSecondsSinceEpoch_);
    }
private:
    int64_t microSecondsSinceEpoch_;
};
