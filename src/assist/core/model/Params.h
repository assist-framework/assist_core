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

    class InitParams : public BaseParameter::InitParams {
    public:
        T m_value;

        InitParams(BaseParameter * p, const std::string & name, const std::string & help, ParametricObject * o)
        : BaseParameter::InitParams(p,name,help,o) {}

        InitParams(BaseParameter * p, T v, const std::string & name, const std::string & help, ParametricObject * o)
        : BaseParameter::InitParams(p,name,help,o)
        , m_value(v) {}
    };

    Params(const InitParams & init)
    : BaseTDataContainer<T>(init.m_value)
    , BaseParameter(init.m_name, init.m_help,init.m_owner) {
        addListener(this);
    }

    virtual ~Params() {}

    const std::string & getName() const { return BaseParameter::getName(); }

    InternalDataContainer & internalData() override { return m_internalData; }

    void notify_data_change() override {
        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }


	void notify_data_deleted() {}

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

private:
    InternalDataContainer m_internalData;
    std::vector<std::function<void()> > m_callbacks;
};


}
