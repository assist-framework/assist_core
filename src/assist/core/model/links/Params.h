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

#include <assist/core/model/Base.h>

namespace assist::core {

template<class T>
class Params : public BaseParameter, virtual public BaseTDataContainer<T>, public BaseDataContainer::Listener  {
public:

    class InitParams : public BaseParameter::BaseInitParams {
    public:
        T m_value;

        InitParams(const std::string & name, const std::string & help, ParametricObject * o)
        : BaseParameter::BaseInitParams(name,help,o) {}

        InitParams(T v, const std::string & name, const std::string & help, ParametricObject * o)
        : BaseParameter::BaseInitParams(name,help,o)
        , m_value(v) {}
    };

    Params(const InitParams & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseParameter(init)
    , m_owner(NULL)
    , m_internalData(this) {
        setOwner(init.m_owner);
    }

    Params(const std::string & name, const std::string & help)
    : BaseParameter(BaseInitParams(name,help,NULL))
    , m_owner(NULL)
    , m_internalData(this) {
        //no registration of the params, the owner is not yet known
    }

    Params(T v, const std::string & name, const std::string & help)
    : BaseTDataContainer<T>(v)
    , BaseParameter(BaseInitParams(name,help,NULL))
    , m_owner(NULL)
    , m_internalData(this) {
        //no registration of the params, the owner is not yet known
    }

    virtual ~Params() {}

    const std::string & getName() const { return BaseParameter::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    void notify_data_change() override {
        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

    void setOwner(ParametricObject * owner) {
        if (m_owner!=NULL) m_owner->unregisterParam(this);

        m_owner = owner;
        m_owner->registerParam(this);

        addListener(this);
    }

	void notify_data_deleted() {}

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

private:
    std::vector<std::function<void()> > m_callbacks;
    ParametricObject * m_owner;
    InternalDataContainer m_internalData;
};


}

namespace assist {

template<class T>
using Params=core::Params<T>;

}
