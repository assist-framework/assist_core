#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>
#include <memory>

#include <assist/core/model/Base.h>
#include <assist/core/model/TaskEvent.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {

class TaskRequirements;
class TaskInputs;

class BaseSignalOut : public virtual BaseConnectable {
    friend class SignalHandler;
public:

    typedef std::shared_ptr<BaseSignalOut> SPtr;
    typedef std::weak_ptr<BaseSignalOut> WPtr;

    BaseSignalOut(const InitSignalOut & init)
    : m_internalData(this)
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help) {}

    bool canAddInput(BaseConnectable *) override { return false; }

    bool canAddOutput(BaseConnectable *) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * ) override {}

    void delOutput(BaseConnectable * ) override {}

    bool hasInput() const override { return false; }

    bool hasOutput() const override { return false; }

    virtual bool acceptEventType(const std::type_info & event_type) = 0;

    const char * getName() const override  { return m_name; }

    InternalDataContainer & internalData() override { return m_internalData; }

    BaseLinkContainer * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

    virtual BaseSignal * getSignal() = 0;

protected:
    InternalDataContainer m_internalData;
    BaseLinkContainer * m_owner;
    const char * m_name;
    const char * m_help;
};

class BaseSignalIn : public virtual BaseConnectable {
public:

    BaseSignalIn(const InitSignalIn & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
    , m_internalData(this) {}

    typedef std::shared_ptr<BaseSignalIn> SPtr;
    typedef std::weak_ptr<BaseSignalIn> WPtr;

    const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

    bool hasInput(BaseConnectable * l) {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    void add_task_on_event(const std::type_info & info, LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->add_task_on_event(info,t);
        }
    }

    void del_task_on_event(const std::type_info &info, LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->del_task_on_event(info,t);
        }
    }

    bool hasInput() const override { return m_connectedLinks.size(); }

    bool hasOutput() const override { return false; }

    bool canAddInput(BaseConnectable * l) override;

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * l) override;

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * l) override;

    void delOutput(BaseConnectable * ) override {}

    inline InternalDataContainer & internalData() override { return m_internalData; }

    const char * getType() { return "signal"; }

    unsigned size() { return m_connectedLinks.size(); }

    const char * getName() const override { return m_name; }

    BaseLinkContainer * getOwner() { return m_owner; }

    const char * getHelp() const override { return m_help; }

    void setLinkOwner(BaseLinkContainer * o) { m_owner = o; }

    const std::string getOwnerPath() const override {
        return m_owner->getPath();
    }

protected:
    const char * m_name;
    const char * m_help;
    BaseLinkContainer * m_owner;
    InternalDataContainer m_internalData;
    std::vector<BaseConnectable*> m_connectedLinks;

};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
template<class T>
class SignalIn : public BaseSignalIn {
public:

    SignalIn(const InitSignalIn & init)
    : BaseSignalIn(init)
    , m_allocator(BaseAllocator::create_SignalIn(init.m_owner,this)) {}

    const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

    bool isConnected(BaseConnectable * l) {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    inline InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info& getTypeInfo() const override { return typeid(T); }

    unsigned size() { return m_connectedLinks.size(); }

private:
    BaseAllocator::UPtr m_allocator;

    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

template<class EV>
class SignalOut : public BaseSignalOut {
public:

    Signal<EV> signal_event;

    SignalOut(const InitSignalOut & init)
    : BaseSignalOut(init)
    , m_allocator(BaseAllocator::create_SignalOut(init.m_owner,this)) {}

    const std::type_info& getTypeInfo() const override { return typeid(EV); }

    BaseSignal * getSignal() override { return &signal_event; }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        signal_event.notify(args...);
    }

    inline void do_notify_event(EV * ev) const {
        signal_event.do_notify_event(ev);
    }

    bool acceptEventType(const std::type_info & event_type) override {
        return event_type == typeid(EV);
    }

    unsigned getNbEvent() const override {
        unsigned res = 0;
        res += signal_connection.getNbEvent();
        res += signal_disconnection.getNbEvent();
        res += signal_event.getNbEvent();
        return res;
    }

    void add_task_on_event(const std::type_info & event_type, LocalTask* t) override {
        if (event_type != typeid(TaskEvent_Any)) {
            if (! acceptEventType(event_type)) {
                std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                    core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
                return;
            }
        }
        signal_event.add_task_on_event(t);
    }

    void del_task_on_event(const std::type_info & event_type, LocalTask* t) override {
        if (event_type != typeid(TaskEvent_Any)) {
            if (! acceptEventType(event_type)) {
                std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                    core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
                return;
            }
        }
        signal_event.del_task_on_event(t);
    }

private:
    BaseAllocator::UPtr m_allocator;
    const BaseAllocator::UPtr & getAllocator() const override { return m_allocator; }
};

}

namespace assist {

template<class T>
using SignalIn=core::SignalIn<T>;

template<class T>
using SignalOut=core::SignalOut<T>;

}
