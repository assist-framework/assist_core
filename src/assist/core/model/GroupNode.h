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
#include <unordered_set>

#include <assist/core/model/links/Params.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/links/Signals.h>
#include <assist/core/helper/AdvancedTimer.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/LocalTask.h>

namespace assist::core {

class GroupNode : public BaseNode {
public:

    Params<std::string> d_name;
    Params<bool> d_printLog;

    GroupNode()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
    , m_internalData(this)
    {}

    virtual ~GroupNode() {}

    void setName(const std::string & name) override { d_name.setValue(name); }

    virtual const std::string & getName() const override { return d_name.getValue(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    const InternalDataContainer & internalData() const  { return m_internalData; }

//    inline typename BaseLink::InitLink initLink(BaseLink * /*l*/, const char * name, const char * help) {
//        return typename BaseLink::InitLink(name,help,this);
//    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInout initData(DataLinkInOut<T> * , const T & v, const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInout(v,name,help,this);
    }

    template<class T>
    inline typename DataLinkInOut<T>::InitLinkInoutValue initData(DataLinkInOut<T> * , const char * name, const char * help) {
        return typename DataLinkInOut<T>::InitLinkInoutValue(name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initData(Params<T> * , const T & v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParamsValue initData(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParamsValue(name,help,this);
    }

    const std::type_info& getTypeInfo() const override {
        return typeid(*this);
    }

    const std::stringstream& getInternalStream() const { return stream; }

    virtual void load_object(core::helper::TreeElement::SPtr node) override {}

    virtual void save_object(core::helper::TreeElement::SPtr node) override {}

    virtual bool load_connection(core::helper::TreeElement::SPtr connection) {}

    virtual void save_connection(core::helper::TreeElement::SPtr root) {}

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;

};


}
