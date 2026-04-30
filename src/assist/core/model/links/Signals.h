#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/tasks/TaskInputs.h>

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

    virtual const std::type_info& getSignalTypeInfo() const = 0;

    bool acceptEventType(const std::type_info & event_type) {
        return getSignal()->getSignalTypeInfo() == event_type;
    }

    const char * getName() const override { return m_name; }

    InternalDataContainer & internalData() override { return m_internalData; }

    BaseLocalTask * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    virtual BaseInternalSignal * getSignal() = 0;

    unsigned getNbEvent() const {
        return m_nb_event;
    }

    virtual bool canConnect(TaskInput_BaseConnectable * c, std::stringstream* err = nullptr) = 0;

    virtual void connect(TaskInput_BaseConnectable *) = 0;

    virtual void disconnect(TaskInput_BaseConnectable *) = 0;

    BaseConnectableOwner * getConnectableOwner() const override { return m_owner->getConnectableOwner(); }

    bool isInputConnectable() const override { return false; }

    bool isOutputConnectable() const override { return true; }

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

    InternalSignal<EV> signal_event;

    SignalOut(const BaseInitSignalOut & init)
    : BaseSignalOut(init)
    , signal_event(this)
    {
        // m_deallocator.add_delete_callback(this,[this]() {
            // clear_input_output();
        // });
    }

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~SignalOut() {
        destroySentinelle();
    }

    const std::type_info& getSignalTypeInfo() const override { return typeid(EV); }

    const std::type_info& getTypeInfo() const override { return typeid(EV); }

    BaseInternalSignal * getSignal() override { return &signal_event; }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        m_nb_event++;
        signal_event.notify_event(args...);
    }

    inline void notify(EV * ev) const {
        m_nb_event++;
        signal_event.notify(ev);
    }

    bool canConnect(TaskInput_BaseConnectable *c, std::stringstream* err = nullptr) override {
        if (c == nullptr) {
            if (err) *err << "Connection failed: target connectable pointer is null.";
            return false;
        }

        if (!can_validate_output_path(c, err))
            return false;

        return c->canConnect(&signal_event, err);
    }

    void connect(TaskInput_BaseConnectable * c) override {
        if (! canConnect(c)) return;

        validate_output_path(c);
        c->connect(&signal_event);
    }

    void disconnect(TaskInput_BaseConnectable * c) override {
        c->disconnect(&signal_event);
    }

    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

};

}

namespace assist {

// template<class T>
// using SignalIn=core::SignalIn<T>;

template<class T>
using SignalOut=core::SignalOut<T>;

}
