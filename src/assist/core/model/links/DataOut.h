#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

template<class T>
class DataOut : public Params<T> {
public:
    DataOut(const typename Params<T>::InitParams & init)
    : BaseTDataContainer<T>(init.m_value)
    , Params<T>(init){
        this->addFlag(BaseParameter::EXPORT_OUT);
    }

    DataOut(const typename Params<T>::InitParamsValue & init)
    : BaseTDataContainer<T>(init.m_value)
    , Params<T>(init){
        this->addFlag(BaseParameter::EXPORT_OUT);
    }

    virtual ~DataOut() {
        this->notify_delete_to_listeners();
    }
};

template<class T>
class DataIn : public Params<T> {
public:
    DataIn(const typename Params<T>::InitParams & init)
    : BaseTDataContainer<T>(init.m_value)
    , Params<T>(init){
        this->addFlag(BaseParameter::EXPORT_IN);
    }

    DataIn(const typename Params<T>::InitParamsValue & init)
    : BaseTDataContainer<T>(init.m_value)
    , Params<T>(init){
        this->addFlag(BaseParameter::EXPORT_IN);
    }

    virtual ~DataIn() {
        this->notify_delete_to_listeners();
    }
};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

template<class T>
using DataIn=core::DataIn<T>;

}
