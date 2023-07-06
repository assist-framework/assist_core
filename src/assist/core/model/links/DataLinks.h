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
class DataLinkIn : public BaseDataLinkIn {
public:
    typedef std::shared_ptr<DataLinkIn<T> > SPtr;
    typedef std::weak_ptr<DataLinkIn<T> > WPtr;

    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    {
        init.m_owner->registerInputLink(this);
    }

    virtual ~DataLinkIn() {
        if (m_link)
            m_link->delListener(this);//Make sure the connected data forgets about me
    }

    std::string getValueString() const override {
        if (m_link) return m_link->getValueString();
        return "";
    }

    void setValueString(const char * ) override {
        //nothing to do the value will never be saved here
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }


    inline BaseDataContainer * getLinked() const { return m_link; }

    inline bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    virtual void dataDeleted() override final
    {
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
        m_link = NULL;
    }

    void connect(BaseDataContainer * l) override {
        disconnect();

        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
        }
    }

    void disconnect() override {
        if (m_link) {
            m_disconnectionState = true;
            m_link->delListener(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    inline bool isConnected() const override { return (!m_disconnectionState) && (m_link != NULL); }


    virtual bool isValid() const override
    {
        if(isConnectedToData())
            return getLinked()->isValid();
        else
            return false;
    }


    bool isConnectedToData() const override {
        if ((m_link == NULL )|| m_disconnectionState) return false;
        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
            return data->isConnectedToData();
        }
        return true;
    }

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
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
};


template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    typedef std::shared_ptr<DataLinkOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkOut<T> > WPtr;

    DataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false) {
        init.m_owner->registerOutputLink(this);
    }

    virtual ~DataLinkOut() {
        if (m_link)
        {
            m_link->delListener(this);//Make sure the connected data forgets about me
            m_link->delWriter(this);
        }
    }

    bool canConnect(BaseDataContainer * l) {
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            m_link->addWriter(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
//            T & value = *(reinterpret_cast<T*>(m_link->getValueVoid()));
        }
    }

    virtual void dataDeleted() override final {
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
        m_link = NULL;
    }

    void disconnect() override {
        if (m_link) {
            m_disconnectionState = true;
            m_link->delListener(this);
            m_link->delWriter(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);//            T & value = *(reinterpret_cast<T*>(m_link->getValueVoid()));
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (m_link != NULL);
    }

    bool isConnectedToData() const override {
        return isConnected();
    }

    inline BaseDataContainer * getLinked() const { return m_link; }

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

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }


    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut   {
public:
    typedef std::shared_ptr<DataLinkInOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkInOut<T> > WPtr;

    DataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_caster(CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false) {
        init.m_owner->registerInOutputLink(this);
    }

    virtual ~DataLinkInOut() {
        if (m_link)
            m_link->delListener(this); //Make sure the connected data forgets about me
    }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    bool canConnect(BaseDataContainer * l) override {
        if (l==this) return false;
        return m_caster->canCast(l->getTypeInfo());
    }

    void connect(BaseDataContainer * l) override {
        disconnect();

        if (!canConnect(l)) return;

        m_link = l;

        if (m_link) {
            m_link->addListener(this);
            TaskEvent_Connection::UPtr tempEvent = TaskEvent_Connection::create();
            notify_event(tempEvent);
            if(isValid())
            {
                TaskEvent::UPtr tempEventValidation = TaskEvent_DataValidation::create();
                notify_event(tempEventValidation);
            }
//            notify_listeners();
        }
    }

    virtual bool isValid() const
    {
        if(isConnectedToData())
            return getSourceData()->isValid();
        else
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
            m_link->delListener(this);
            TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
            notify_event(tempEvent);

            TaskEvent::UPtr tempEventValidation = TaskEvent_DataInvalidation::create();
            notify_event(tempEventValidation);

            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    virtual void dataDeleted() override final
    {
        TaskEvent_Disconnection::UPtr tempEvent = TaskEvent_Disconnection::create();
        notify_event(tempEvent);
        m_link = NULL;
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (m_link != NULL);
    }

    bool isConnectedToData() const override {
        if ((m_link == NULL )|| m_disconnectionState) return false;
        if (BaseDataLinkInOut* data = dynamic_cast<BaseDataLinkInOut*>(m_link)) {
            return data->isConnectedToData();
        }
        return true;
    }



    inline BaseDataContainer* getLinked() const {
        return m_link;
    }

    virtual void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        else return NULL;
    }

    inline BaseDataContainer*  getSourceData()
    {
        if(DataLinkInOut<T>* dlio = dynamic_cast<DataLinkInOut<T>*>(m_link))
            return dlio->getSourceData();
        else
            return m_link;
    }

    inline const BaseDataContainer*  getSourceData() const
    {
        if(DataLinkInOut<T>* dlio = dynamic_cast<DataLinkInOut<T>*>(m_link))
            return dlio->getSourceData();
        else
            return m_link;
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

    void globalEndEdit()
    {
        getSourceData()->endEdit();
    }

    void localEndEdit()
    {
        incrementNumberOfModification();
        if(checkValidityChange())
            sendValidityChange();
        TaskEvent::UPtr tempEvent = TaskEvent_Modification::create(this);
        this->notify_listeners(tempEvent);
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    virtual void incrementNumberOfModification() final { if (m_link) m_link->incrementNumberOfModification(); }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer* m_link;
    CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;

};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
template<class T>
class DataListInput : public BaseDataListInput {
public:
    typedef std::shared_ptr<DataListInput<T> > SPtr;
    typedef std::weak_ptr<DataListInput<T> > WPtr;


    DataListInput(const BaseLink::InitLink & init)
    : BaseDataListInput(init)
    , m_last_data_change(NULL)
    , m_internalData(this)
    , m_caster(CanCast::create(typeid(T))) {
        init.m_owner->registerListInput(this);
    }

//    const std::string & getName() const override { return m_name; }

    const std::set<BaseDataContainer*> & getLinked() const override { return m_connectedLinks; }

    bool isConnected(BaseDataContainer * l) override {
        return (m_connectedLinks.find(l)!=m_connectedLinks.end());
    }

    void connect(BaseDataContainer * l) override {
        if(!canConnect(l)) return;

        m_connectedLinks.insert(l);
        l->addListener(this);
//		l->connect(this);
//		onConnection(l);

        m_last_data_change = l;
        core::TaskEvent::UPtr connection = TaskEvent_Connection::create();
        core::TaskEvent::UPtr modification = TaskEvent_Modification::create(l);
        notify_event(connection);
        notify_event(modification);
    }

    void disconnect(BaseDataContainer * l) override {
        if(!l) return;

        l->delListener(this);
        m_connectedLinks.erase(l);

        m_last_data_change = l;

        core::TaskEvent::UPtr disconnection = TaskEvent_Disconnection::create();
        core::TaskEvent::UPtr modification = TaskEvent_Modification::create(l);
        notify_event(disconnection);
        notify_event(modification);
    }

    void notify_data(TaskEvent::UPtr& ev) override {
        if (ev->dynamicType() == TaskEvent_Modification::staticType())
            m_last_data_change = ((TaskEvent_Modification*) ev.get())->getData();
        else
            m_last_data_change = NULL;

        notify_event(ev);
    }

    void notify_data_deleted(BaseDataContainer * d) override {
        m_last_data_change = NULL;
        disconnect(d);
    }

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

        inline const T & operator*() const { return (*reinterpret_cast<T*>((*m_iterator)->getValueVoid())); }

        inline void operator++(int) { m_iterator++; }
    private:
        std::set<BaseDataContainer*>::const_iterator m_iterator;
    };

    ConstListIterator cbegin() const { return ConstListIterator(m_connectedLinks.cbegin()); }

    ConstListIterator cend() const { return ConstListIterator(m_connectedLinks.cend()); }

    unsigned sizeConnected() { return m_connectedLinks.size(); }

protected:
    void notify_event(TaskEvent::UPtr& e) override {
        m_owner->notify_link(e,this);
    }

    BaseDataContainer * m_last_data_change;
    std::set<BaseDataContainer*> m_connectedLinks;
    InternalDataContainer m_internalData;
    CanCast::UPtr m_caster;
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
