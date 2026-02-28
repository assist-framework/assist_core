#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/model/Allocator.h>

namespace assist::core {



template<class T>
class Params : public virtual ConnectableData<T> {
    friend class ObjectFactory;

public:

    Params(const InitParamsDefault<T> & init)
    : m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    {
        m_owner->registerParam(this);

        this->signal_modification.add_requirement_on_event(this,make_trampoline<&Params::notify_signal_on_modification>(this));
    }

    Params(InitParamsValue<T> && init)
    : ConnectableData<T>(std::move(init.m_value))
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    {
        m_owner->registerParam(this);

        this->signal_modification.add_requirement_on_event(this,make_trampoline<&Params::notify_signal_on_modification>(this));
    }

    Allocator::Sentinelle destroySentinelle() const override { return Allocator::Sentinelle(this); }

    virtual ~Params() {
        destroySentinelle();
        m_owner->unregisterParam(this);
    }

    const char * getName() const override { return m_name; }

    const char * getHelp() const override { return m_help; }

    BaseConnectableOwner * getConnectableOwner() override { return m_owner; }

    InternalDataContainer & internalData() override { return m_internalData; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath() +  "."  +  getName();
    }

    inline size_t add_callback(std::function<void()> f) {
        size_t key = m_callbacks.size();
        while (m_callbacks.find(key) != m_callbacks.end()) key++;
        m_callbacks[key] = f;
        return key;
    }

    inline void del_callback(size_t key) {
        m_callbacks.erase(key);
    }

    void notify_signal_on_modification(core::TaskEvent_Modification * ) {
        for (auto it=m_callbacks.cbegin();it!=m_callbacks.cend();it++) {
            it->second();
        }
    }

private:
    ParamsContainer * m_owner;
    const char * m_name;
    const char * m_help;
    InternalDataContainer m_internalData;
    std::map<size_t,std::function<void()> > m_callbacks;
};


}


namespace assist {

template<class T>
using Params=core::Params<T>;

}
