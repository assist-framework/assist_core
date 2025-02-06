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

#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

class BaseDataOut {
public:
    virtual ~BaseDataOut() {}
};

template<class T>
class DataOut : public Params<T>, public BaseDataOut {
public:
    DataOut(const typename Params<T>::InitParams & init)
    : Params<T>(init) {}

    DataOut(const typename Params<T>::InitParamsValue & init)
    : Params<T>(init){}

    virtual ~DataOut() {
        this->notify_delete_to_listeners();
    }
};

//template<class T>
//class DataIn : public Params<T> {
//public:
//    DataIn(const typename Params<T>::InitParams & init)
//    : Params<T>(init){}

//    DataIn(const typename Params<T>::InitParamsValue & init)
//    : Params<T>(init) {}

//    virtual ~DataIn() {
//        this->notify_delete_to_listeners();
//    }
//};

}

namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

//template<class T>
//using DataIn=core::DataIn<T>;

}
