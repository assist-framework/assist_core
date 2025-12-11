#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {

class BaseSignalOut : public virtual BaseConnectable {
    friend class SignalHandler;
public:

    BaseSignalOut(const BaseInitSignalOut & init)
    : m_internalData(this)
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_nb_event(0) {
        m_owner->registerSignalOut(this);
    }

    virtual ~BaseSignalOut() {
        m_owner->unregisterSignalOut(this);
    }

    bool acceptEventType(const std::type_info & event_type) {
        return getSignal()->getTypeInfo() == event_type;
    }

    const char * getName() const override { return m_name; }

    InternalDataContainer & internalData() override { return m_internalData; }

    BaseLocalTask * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

    virtual BaseSignal * getSignal() = 0;

    unsigned getNbEvent() const {
        return m_nb_event;
    }

protected:
    InternalDataContainer m_internalData;
    BaseLocalTask * m_owner;
    const char * m_name;
    const char * m_help;
    mutable unsigned m_nb_event;
};

template<class EV>
class SignalOut : public BaseSignalOut {
public:

    Signal<EV> signal_event;

    SignalOut(const BaseInitSignalOut & init)
    : BaseSignalOut(init)
    , signal_event(this)
    {
        // m_deallocator.add_delete_callback(this,[this]() {
            // clear_input_output();
        // });
    }

    const std::type_info& getTypeInfo() const override { return typeid(EV); }

    BaseSignal * getSignal() override { return &signal_event; }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        m_nb_event++;
        signal_event.notify_event(args...);
    }

    inline void notify(EV * ev) const {
        m_nb_event++;
        signal_event.notify(ev);
    }

    Allocator * allocator() override { return &m_deallocator; }

private:
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete

};

}

namespace assist {

// template<class T>
// using SignalIn=core::SignalIn<T>;

template<class T>
using SignalOut=core::SignalOut<T>;

}
