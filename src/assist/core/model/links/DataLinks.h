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

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

template<class T>
class DataLinkIn : public BaseDataLinkIn, public DataDeleteListener {
public:
    typedef std::shared_ptr<DataLinkIn<T> > SPtr;
    typedef std::weak_ptr<DataLinkIn<T> > WPtr;

    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    {
        init.m_owner->registerInputLink(this);
    }

    virtual ~DataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);

        disconnect();
    }

//    virtual BaseDataContainer*  getData() override {
//        if (m_link) return m_link->getData();
//        return NULL;
//    }

    bool hasData(BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->del_task_on_event(info,i,t);
    }

    std::string getValueString() const {
        if (m_link) return m_link->getValueString();
        return std::string("");
    }

//    long getNumberOfModification() const override {
//        if (m_link) return m_link->getNumberOfModification();
//        return 0;
//    }

    inline BaseDataContainer * getLinked() const {
        if (m_link) return m_link;
        return NULL;
    }

    inline bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        if (!canConnect(l)) return;
        disconnect();

        m_link = l;

        if (m_link) {
            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void disconnect() override {
        if (m_link) {
            m_disconnectionState = true;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    inline bool isConnected() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

    void notify_data_deleted(BaseDataContainer * l) override {
        if (l==m_link) disconnect();
    }

//    bool isConnectedToData() const override {
//        if ((m_link == NULL )|| m_disconnectionState) return false;
//        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
//            return data->isConnectedToData();
//        }
//        return true;
//    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    virtual void * getValueVoid() { return m_link->getValueVoid(); }

    inline const T & getValue() const {
        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
};


template<class T>
class DataLinkOut : public BaseDataLinkOut, public DataDeleteListener {
public:
    typedef std::shared_ptr<DataLinkOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkOut<T> > WPtr;

    DataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false) {
        init.m_owner->registerOutputLink(this);
    }

    virtual ~DataLinkOut() {
        if (m_owner)
            m_owner->unregisterOutputLink(this);

        disconnect();
    }

    bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        if (!canConnect(l)) return;
        disconnect();

        m_link = l;

        if (m_link) {
            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void disconnect() override {
        if (m_link) {
            m_disconnectionState = true;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

//    virtual BaseDataContainer*  getData() override {
//        if (m_link) return m_link->getData();
//        return NULL;
//    }

    bool hasData(BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->del_task_on_event(info,i,t);
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

//    bool isConnectedToData() const override {
//        return isConnected();
//    }

    inline BaseDataContainer * getLinked() const {
        if (BaseDataLink * l = dynamic_cast<BaseDataLink*>(m_link)) return l->getLinked();
        return m_link;
    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    inline T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    inline const T & getValue() const {
        return *(reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        return m_link->endEdit();
    }

//    long getNumberOfModification() const override {
//        if (m_link) return m_link->getNumberOfModification();
//        return 0;
//    }

    InternalDataContainer & internalData() override { return m_internalData; }

    void notify_data_deleted(BaseDataContainer * l) override {
        if (l==m_link) disconnect();
    }

private:
    BaseDataContainer * m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut, public DataDeleteListener {
public:
    typedef std::shared_ptr<DataLinkInOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkInOut<T> > WPtr;

    DataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false) {
        init.m_owner->registerInOutputLink(this);
    }

    virtual ~DataLinkInOut() {
        if (m_owner)
            m_owner->unregisterInOutputLink(this);

        disconnect();
    }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    bool canConnect(BaseDataContainer * l) override {
        if (l==this) return false;
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        if (!canConnect(l)) return;
        disconnect();

        m_link = l;

        if (m_link) {
            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    virtual bool isValid() const {
        if (m_link) return m_link->isValid();
        return false;
    }

    std::string getValueString() const override {
        if (m_link) return m_link->getValueString();
        return "";
    }

    void setValueString(const char * ) override {
        //nothing to do the value will never be saved here
    }

    void disconnect() override {
        if (m_link) {
            m_disconnectionState = true;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

//    bool isConnectedToData() const override {
//        if ((m_link == NULL )|| m_disconnectionState) return false;
//        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
//            return data->isConnectedToData();
//        }
//        return true;
//    }

    inline BaseDataContainer* getLinked() const {
        if (BaseDataLink * l = dynamic_cast<BaseDataLink*>(m_link)) return l->getLinked();
        return m_link;
    }

    virtual void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        else return NULL;
    }

//    virtual BaseDataContainer*  getData() override {
//        if (m_link) return m_link->getData();
//        return NULL;
//    }

    bool hasData(BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_link) m_link->del_task_on_event(info,i,t);
    }

    inline const T & getValue() const {
        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->getValueVoid()));
    }

    void endEdit() override {
        auto link = getLinked();
        if (link)
            return link->endEdit();
    }

    void localEndEdit() {
        notify_event(TaskEvent_Modification::create(this));
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    void notify_data_deleted(BaseDataContainer * l) override {
        if (l==m_link) disconnect();
    }

private:
    BaseDataContainer* m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;

};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
template<class T>
class DataListInput : public BaseDataListInput, public DataDeleteListener {
public:
    typedef std::shared_ptr<DataListInput<T> > SPtr;
    typedef std::weak_ptr<DataListInput<T> > WPtr;


    DataListInput(const BaseLink::InitLink & init)
    : BaseDataListInput(init)
    , m_last_data_change(NULL)
    , m_internalData(this)
    , m_caster(helper::CanCast::create(typeid(T))) {
        init.m_owner->registerListInput(this);
    }

    virtual ~DataListInput() {
        if (m_owner)
            m_owner->unregisterListInput(this);

        std::set<BaseDataContainer*> connected = m_connectedLinks;
        for (auto it=connected.cbegin();it!=connected.cend();it++) {
            disconnect(*it);
        }
    }

    bool hasData(BaseDataContainer * d) override {
        return m_connectedLinks.find(d)!=m_connectedLinks.cend();
    }

    void add_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_last_data_change)
            m_last_data_change->add_task_on_event(info,i,t);
        else {
            for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
                (*it)->add_task_on_event(info,i,t);
            }
        }
    }

    void del_task_on_event(const std::type_info & info, TaskNode * i,LocalTask* t) override {
        if (m_last_data_change)
            m_last_data_change->del_task_on_event(info,i,t);
        else {
            for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
                (*it)->del_task_on_event(info,i,t);
            }
        }
    }

//    const std::string & getName() const override { return m_name; }

    const std::set<BaseDataContainer*> & getLinked() const override { return m_connectedLinks; }

    bool isConnected(BaseDataContainer * l) override {
        return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    void connect(BaseDataContainer * l) override {
        if(!canConnect(l)) return;

        l->addListner(this);
        m_last_data_change = l;
        m_connectedLinks.insert(l);
        if (m_owner) m_owner->notify_connection(this);
    }

    void disconnect(BaseDataContainer * l) override {
        if(!l) return;

        l->delListner(this);
        m_last_data_change = l;
        m_connectedLinks.erase(l);
        if (m_owner) m_owner->notify_disconnection(this);
    }

    void notify_data_deleted(BaseDataContainer * l) override {
        disconnect(l);
    }

//    void notify_data(TaskEvent::UPtr& ev) override {
//        if (ev->dynamicType() == TaskEvent_Modification::staticType())
//            m_last_data_change = ((TaskEvent_Modification*) ev.get())->getData();
//        else
//            m_last_data_change = NULL;

//        notify_event(ev);
//    }

//    void notify_data_deleted(BaseDataContainer * d) override {
//        m_last_data_change = NULL;
//        disconnect(d);
//    }

    bool canConnect(BaseDataContainer * l) override {
        if(!l) return false;

        auto it = m_connectedLinks.find(l);
        if (it != m_connectedLinks.cend()) return false;;

        return m_caster->canCast(l->getTypeInfo());
    }

    BaseDataContainer * getLastDataChange() {
        return m_last_data_change;
    }

    const T & getLastValueChange() {
        return (*reinterpret_cast<T*>(m_last_data_change->getValueVoid()));
    }


    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    class ConstListIterator {
    public:
        inline ConstListIterator(const std::set<BaseDataContainer*>::const_iterator & it) : m_iterator(it) {}

        inline bool operator!=(const ConstListIterator & it) const { return m_iterator!=it.m_iterator; }

        inline const T & operator*() const {
            return (*reinterpret_cast<T*>((*m_iterator)->getValueVoid()));
        }

        inline void operator++(int) { m_iterator++; }
    private:
        std::set<BaseDataContainer*>::const_iterator m_iterator;
    };

    ConstListIterator cbegin() const { return ConstListIterator(m_connectedLinks.cbegin()); }

    ConstListIterator cend() const { return ConstListIterator(m_connectedLinks.cend()); }

    unsigned sizeConnected() { return m_connectedLinks.size(); }

protected:
    BaseDataContainer * m_last_data_change;
    std::set<BaseDataContainer*> m_connectedLinks;
    InternalDataContainer m_internalData;
    helper::CanCast::UPtr m_caster;
};

}

namespace assist {

template<class T>
using DataLinkIn=core::DataLinkIn<T>;

template<class T>
using DataLinkOut=core::DataLinkOut<T>;

template<class T>
using DataLinkInOut=core::DataLinkInOut<T>;

template<class T>
using DataListInput=core::DataListInput<T>;

}
