#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <ros2/flow/model/Base.h>

namespace ros2::flow {

template<class T>
class Params : public BaseParameter, virtual public BaseTData<T>  {
public:

    class InitParams : public BaseParameter::InitParams {
    public:
        T m_value;

        InitParams(BaseParameter * p, const std::string & name, const std::string & help, BaseNode * o)
        : BaseParameter::InitParams(p,name,help,o) {}

        InitParams(BaseParameter * p, T v, const std::string & name, const std::string & help, BaseNode * o)
        : BaseParameter::InitParams(p,name,help,o)
        , m_value(v) {}
    };

    Params(const InitParams & init)
    : BaseTData<T>(init.m_value)
    , BaseParameter(init.m_name, init.m_help,init.m_owner) {}

    virtual ~Params() {
        std::cout << "DELETE Params " << this->getName() << std::endl;
        std::cout << "The Params has " << m_internalData.size() << " internal data" << std::endl;
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    InternalDataContainer m_internalData;
};


}
