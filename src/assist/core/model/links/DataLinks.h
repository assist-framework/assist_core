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

#include <assist/core/model/BaseData.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseConnectableLink, public DataDeleteListener {
public:
    typedef std::shared_ptr<BaseDataLink> SPtr;
    typedef std::weak_ptr<BaseDataLink> WPtr;

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseConnectableLink(init) {}

    virtual BaseDataContainer * getLinked() const = 0;

    virtual bool isConnected() const = 0;

    inline bool isValid() const {
        if(isConnected())
            return getLinked()->isValid();
        else
            return false;
    }

    void notify_data_deleted(BaseDataContainer * l) override {
        disconnect(l);
    }
};

class BaseDataLinkIn : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkIn() {}

    const std::string & getName() const { return m_name; }

    bool hasData(const BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "in"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

    virtual bool load_connection(core::helper::TreeElement::SPtr connection);
};

class BaseDataLinkOut : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkOut() {}

    bool hasData(const BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "out"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

    virtual bool load_connection(core::helper::TreeElement::SPtr connection);
};

class BaseDataLinkInOut : public BaseDataLink, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    {}

    virtual ~BaseDataLinkInOut() {}

    const std::string & getName() const { return m_name; }

    virtual bool isValid() const = 0;

    virtual BaseDataContainer* getDirectLinked() const = 0;

    bool hasData(const BaseDataContainer * d) override { return d==getLinked(); }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getDirectLinked()) getDirectLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        if (getDirectLinked()) getDirectLinked()->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "inout"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

    virtual bool load_connection(core::helper::TreeElement::SPtr connection);
};

class BaseDataListInput : public BaseConnectableLink, public DataDeleteListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseConnectableLink(init) {}

    virtual ~BaseDataListInput() {}

    virtual const std::vector<BaseDataContainer*> & getLinked() const = 0;

    virtual void disconnect(BaseDataContainer * l) = 0;

    virtual bool isConnected(BaseDataContainer * l) = 0;

    void notify_data_deleted(BaseDataContainer * l) override {
        disconnect(l);
    }

    virtual const char * getType() { return "list"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

    virtual bool load_connection(core::helper::TreeElement::SPtr connection);
};

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    typedef std::shared_ptr<DataLinkIn<T> > SPtr;
    typedef std::weak_ptr<DataLinkIn<T> > WPtr;

    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    {
        init.m_owner->registerInputLink(this);
    }

    virtual ~DataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);

        disconnect(m_link);
    }

    long getNumberOfModification() const {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }


    inline BaseDataContainer * getLinked() const override {
        if (BaseDataLink * l = dynamic_cast<BaseDataLink*>(m_link)) return l->getLinked();
        return m_link;
    }

    inline bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        disconnect(m_link);

        m_link = l;

        if (m_link) {
            T * value=NULL;
            m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void disconnect(BaseDataContainer * = NULL) override {
        if (m_link) {
            m_cast_offset = 0;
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

    const std::type_info & getTypeInfo() const { return typeid(T); }

    void * getValueVoid() { return m_link->getValueVoid(); }

    std::string getValueString() const {
        if (m_link) return m_link->getValueString();
        return std::string("");
    }

    inline const T & getValue() const {
//        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));*
        return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
//        return reinterpret_cast<const T*>(m_link->getValueVoid());
        return (const T*) ((char *) m_link->getValueVoid() + m_cast_offset);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
    int m_cast_offset;
};


template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    typedef std::shared_ptr<DataLinkOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkOut<T> > WPtr;

    DataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    {
        init.m_owner->registerOutputLink(this);
    }

    virtual ~DataLinkOut() {
        if (m_owner)
            m_owner->unregisterOutputLink(this);

        disconnect(m_link);
    }


    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        disconnect(m_link);

        m_link = l;

        if (m_link) {
            T * value=NULL;
            m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void disconnect(BaseDataContainer * = NULL) override {
        if (m_link) {
            m_cast_offset = 0;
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

    inline BaseDataContainer * getLinked() const {
        return m_link;
    }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    inline T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->beginEditVoid()));
    }

    inline const T & getValue() const {
//        return *(reinterpret_cast<const T*>(m_link->getValueVoid()));
        return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
//        return reinterpret_cast<const T*>(m_link->getValueVoid());
        return ((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        return m_link->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer * m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
    int m_cast_offset;
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut {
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

        disconnect(m_link);
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        disconnect(m_link);

        m_link = l;

        if (m_link) {
            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    virtual bool isValid() const override {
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

    void disconnect(BaseDataContainer * = NULL) override {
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

    BaseDataContainer* getDirectLinked() const override {
        return m_link;
    }

    BaseDataContainer* getLinked() const override {
        if (BaseDataLink * l = dynamic_cast<BaseDataLink*>(m_link)) return l->getLinked();
        return m_link;
    }

    const void * getValueVoid() override {
        if (m_link) return m_link->getValueVoid();
        else return NULL;
    }

    void * beginEditVoid() override {
        if (m_link) return m_link->beginEditVoid();
        else return NULL;
    }

    inline const T & getValue() const {
        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return reinterpret_cast<const T*>(m_link->getValueVoid());
    }

    T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->beginEditVoid()));
    }

    void endEdit() override {
        auto link = getLinked();
        if (link)
            return link->endEdit();
    }

    void localEndEdit() {
        notify_event(this);
    }

    long getNumberOfModification() const override {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    InternalDataContainer & internalData() override { return m_internalData; }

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
class DataListInput : public BaseDataListInput {
public:
    typedef std::shared_ptr<DataListInput<T> > SPtr;
    typedef std::weak_ptr<DataListInput<T> > WPtr;


    DataListInput(const BaseLink::InitLink & init)
    : BaseDataListInput(init)
    , m_internalData(this)
    , m_caster(helper::CanCast::create(typeid(T))) {
        init.m_owner->registerListInput(this);
    }

    virtual ~DataListInput() {
        if (m_owner)
            m_owner->unregisterListInput(this);

        std::vector<BaseDataContainer*> connected = m_connectedLinks;
        for (auto it=connected.cbegin();it!=connected.cend();it++) {
            disconnect(*it);
        }
    }

    bool isConnected(BaseDataContainer * l) override {
        return hasData(l);
    }

    bool hasData(const BaseDataContainer * l) override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->add_task_on_event(info,i,t);
        }
    }

    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
        for (auto it = m_connectedLinks.cbegin();it!=m_connectedLinks.cend();it++) {
            (*it)->del_task_on_event(info,i,t);
        }
    }

    const std::vector<BaseDataContainer*> & getLinked() const override { return m_connectedLinks; }


    void connect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if(!canConnect(l->getTypeInfo())) return;
        if (isConnected(l)) return;


        T * value=NULL;
        m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        l->addListner(this);
        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        if (m_owner) m_owner->notify_connection(this);
    }

    void disconnect(BaseDataContainer * l) override {
        if(!l) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                l->delListner(this);

                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                m_castOffset.erase(m_castOffset.begin()+i);

                if (m_owner) m_owner->notify_disconnection(this);
                break;
            }
        }
    }

    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    inline InternalDataContainer & internalData() { return m_internalData; }

    const std::type_info & getTypeInfo() const { return typeid(T); }

    unsigned size() { return m_connectedLinks.size(); }

    const T & getValue(unsigned id) {
        return *((const T*) ((char *) m_connectedLinks[id]->getValueVoid() + m_castOffset[id]));
    }

protected:
    std::vector<BaseDataContainer*> m_connectedLinks;
    std::vector<unsigned> m_castOffset;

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
