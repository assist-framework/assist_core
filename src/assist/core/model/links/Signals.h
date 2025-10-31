#pragma once

#include <string>
#include <typeinfo>
#include <cmath>
#include <vector>

#include <assist/core/model/Base.h>
#include <assist/core/model/tasks/TaskEvent.h>
#include <assist/core/model/InternalData.h>

namespace assist::core {

class TaskRequirements;

class BaseSignalOut : public virtual BaseConnectable {
    friend class SignalHandler;
public:

    BaseSignalOut(const BaseInitLink & init)
    : m_internalData(this)
    , m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help) {
        m_owner->registerSignalOut(this);
    }

    virtual ~BaseSignalOut() {
        m_owner->unregisterSignalOut(this);
    }

    bool canAddInput(BaseConnectable *) override { return false; }

    bool canAddOutput(BaseConnectable *) override { return false; }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * l) override { doDelInput(l); }

    void delOutput(BaseConnectable * l) override { doDelOutput(l); }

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

// class BaseSignalIn : public virtual BaseConnectable {
// public:

//     BaseSignalIn(const BaseInitLink & init)
//     : m_name(init.m_name)
//     , m_help(init.m_help)
//     , m_owner(init.m_owner)
//     , m_internalData(this) {
//         m_owner->registerSignalIn(this);
//     }

//     virtual ~BaseSignalIn() {
//         m_owner->unregisterSignalIn(this);
//     }

//     const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

//     bool hasInput(BaseConnectable * l) {
//         for (unsigned i=0;i<m_connectedLinks.size();i++) {
//             if (m_connectedLinks[i] == l) return true;
//         }

//         return false;
//     }

//     void add_task_on_event(const std::type_info & info, BaseLocalTask* t) override {
//         for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
//             (*it)->add_task_on_event(info,t);
//         }
//     }

//     void del_task_on_event(const std::type_info &info, BaseLocalTask* t) override {
//         for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
//             (*it)->del_task_on_event(info,t);
//         }
//     }

//     bool hasInput() const override { return m_connectedLinks.size(); }

//     bool hasOutput() const override { return false; }

//     bool canAddInput(BaseConnectable * l) override;

//     bool canAddOutput(BaseConnectable * ) override { return false; }

//     void addInput(BaseConnectable * l) override;

//     void addOutput(BaseConnectable * ) override {}

//     void delInput(BaseConnectable * l) override;

//     void delOutput(BaseConnectable * l) override { doDelOutput(l); }

//     inline InternalDataContainer & internalData() override { return m_internalData; }

//     const char * getType() { return "signal"; }

//     unsigned size() { return m_connectedLinks.size(); }

//     const char * getName() const override { return m_name; }

//     BaseLinkContainer * getOwner() { return m_owner; }

//     const char * getHelp() const override { return m_help; }

//     void setLinkOwner(BaseLinkContainer * o) { m_owner = o; }

//     const std::string getOwnerPath() const override {
//         return m_owner->getPath();
//     }

// protected:
//     const char * m_name;
//     const char * m_help;
//     BaseLinkContainer * m_owner;
//     InternalDataContainer m_internalData;
//     std::vector<BaseConnectable*> m_connectedLinks;

// };

// /// Base class for links
// /// Note that a DataNodes do not have internal pointers to BaseDataLink
// /// Instead they know which link they have to notify to warn they have been modified
// template<class T>
// class SignalIn : public BaseSignalIn {
// public:

//     SignalIn(const BaseInitLink & init)
//     : BaseSignalIn(init) {
//         m_deallocator.add_delete_callback(this,[this]() {
//             clear_input_output();
//         });
//     }

//     const std::vector<BaseConnectable*> & getLinked() const { return m_connectedLinks; }

//     bool isConnected(BaseConnectable * l) {
//         for (unsigned i=0;i<m_connectedLinks.size();i++) {
//             if (m_connectedLinks[i] == l) return true;
//         }

//         return false;
//     }

//     inline InternalDataContainer & internalData() override { return m_internalData; }

//     const std::type_info& getTypeInfo() const override { return typeid(T); }

//     unsigned size() { return m_connectedLinks.size(); }

//     Allocator * allocator() override { return &m_deallocator; }

// private:
//     Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
// };

template<class EV>
class SignalOut : public BaseSignalOut {
public:

    Signal<EV> signal_event;

    SignalOut(const BaseInitLink & init)
    : BaseSignalOut(init) {
        m_deallocator.add_delete_callback(this,[this]() {
            clear_input_output();
        });
    }

    const std::type_info& getTypeInfo() const override { return typeid(EV); }

    BaseSignal * getSignal() override { return &signal_event; }

    template<class... ARGS>
    inline void notify_event(ARGS... args) const {
        signal_event.notify_event(args...);
    }

    inline void notify(EV * ev) const {
        signal_event.notify(ev);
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

    void add_task_on_event(const std::type_info & event_type, BaseLocalTask* t) override {
        if (event_type != typeid(TaskEvent_Any)) {
            if (! acceptEventType(event_type)) {
                std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                    core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
                return;
            }
        }
        signal_event.do_add_task_on_event(t);
    }

    void del_task_on_event(const std::type_info & event_type, BaseLocalTask* t) override {
        if (event_type != typeid(TaskEvent_Any)) {
            if (! acceptEventType(event_type)) {
                std::cerr << "Cannot del signal " << core::helper::NameDecoder::decodeFullName(event_type) << " on signal " <<
                    core::helper::NameDecoder::decodeFullName(getTypeInfo()) << std::endl;
                return;
            }
        }
        signal_event.do_del_task_on_event(t);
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
