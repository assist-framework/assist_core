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

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {

template<class T>
class Params : public BaseParameter, virtual public BaseTDataContainer<T>  {
public:
    typedef std::shared_ptr<Params<T> > SPtr;
    typedef std::weak_ptr<Params<T> > WPtr;

    class InitParams : public BaseParameter::BaseInitParams {
    public:
        const T & m_value;

        InitParams(const T & v, const std::string & name, const std::string & help, ParametricContainer * o)
        : BaseParameter::BaseInitParams(name,help,o)
        , m_value(v)
        {}
    };

    class InitParamsValue : public BaseParameter::BaseInitParams {
    public:
        T m_value;

        InitParamsValue(const std::string & name, const std::string & help, ParametricContainer * o)
        : BaseParameter::BaseInitParams(name,help,o)
        {}
    };

    Params(const InitParams & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseParameter(init)
    , m_internalData(this) {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    Params(const InitParamsValue & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseParameter(init)
    , m_internalData(this) {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();
    }

    const std::string & getName() const { return BaseParameter::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

//    virtual BaseDataContainer*  getData() override { return this; }

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    void endEdit() override {
        BaseTDataContainer<T>::endEdit();

        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

private:
    std::vector<std::function<void()> > m_callbacks;
    InternalDataContainer m_internalData;
};


}

namespace assist {

template<class T>
using Params=core::Params<T>;

}
