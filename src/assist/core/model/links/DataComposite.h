#pragma once

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

class BaseDataComposite : public BaseLink {
public:
    BaseDataComposite(const char * name,const char * help)
    : BaseLink(BaseLink::InitLink(name,help,NULL)) {}

    virtual ~BaseDataComposite() {}
};

template<class T>
class DataComposite : public BaseDataComposite {
public:

    DataComposite(const char * name,const char * help)
    : BaseDataComposite(name,help) {}

    virtual const std::type_info& getTypeInfo() const {
        return typeid(DataComposite<T>);
    }

};

}

namespace assist {

template<class T>
using DataComposite=core::DataComposite<T>;

}

