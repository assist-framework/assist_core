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

    // bool canAddInput(BaseConnectable *) { return false; }

    // bool canAddOutput(BaseConnectable *) { return false; }

    // void addInput(BaseConnectable * ) {}

    // void addOutput(BaseConnectable * ) {}

    // void delInput(BaseConnectable * l) { doDelInput(l); }

    // void delOutput(BaseConnectable * l) { doDelOutput(l); }

    // bool hasInput() const override { return false; }

    // bool hasOutput() const override { return false; }

    virtual bool acceptEventType(const std::type_info & event_type) = 0;

    const char * getName() const  { return m_name; }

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

//    bool isValid() const override { return false; }

    bool acceptEventType(const std::type_info & event_type) override {
        return event_type == typeid(EV);
    }

//    void add_input_on_event(const std::type_info & ev, BaseLocalTask* t) override {
//        if (typeid(EV) == ev)
//            signal_event.add_input_on_event(t);
//    }

//    void del_input_on_event(const std::type_info & ev, BaseLocalTask* t) override {
//        if (typeid(EV) == ev)
//            signal_event.del_input_on_event(t);
//    }

//    void add_requirement_on_event(const std::type_info & ev, BaseLocalTask* t) override {
//        if (typeid(EV) == ev)
//            signal_event.add_requirement_on_event(t);
//    }

//    void del_requirement_on_event(const std::type_info & ev, BaseLocalTask* t) override {
//        if (typeid(EV) == ev)
//            signal_event.del_requirement_on_event(t);
//    }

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
