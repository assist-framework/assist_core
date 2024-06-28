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
class BaseDataLink : public BaseLink, public BaseConnectableLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataLink> SPtr;
    typedef std::weak_ptr<BaseDataLink> WPtr;

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual BaseDataContainer * getLinked() const = 0;

    void getConnected(std::vector<BaseConnectable *> & c) const {
        c.push_back(getLinked());
    }

    inline bool isValid() const {
        if(isConnected())
            return getLinked()->isValid();
        else
            return false;
    }

    void notify_deleted(BaseConnectable * l) override {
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

    void add_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "in"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

};

class BaseDataLinkOut : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkOut() {}

    void add_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        if (getLinked()) getLinked()->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "out"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

};

class BaseDataLinkInOut : public BaseDataLink, public BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    //small class installed on the input signal (to get event from connected pins)
    class TaskInputsLinkOut : public TaskInputs {
    public:
        TaskInputsLinkOut(BaseDataLinkInOut*l) : m_inout_link(l) {}
        std::string getClassName() { return std::string("Forward Event => ") + m_inout_link->getOwner()->getName() + ":" + m_inout_link->getName(); }
        virtual void clearLinkFromTasks(BaseLink* ) {}
        virtual void install() {}
        virtual void uninstall() {}
    protected:
        BaseDataLinkInOut * m_inout_link;
    };

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    , BaseDataContainer()
    , m_task_input(this)
    , m_link_valid(false)
    {}

//    void add_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
////        if (getLinked()) getLinked()->
//                add_task_on_event(info,i,t);
//    }

//    void del_task_on_event(const std::type_info * info, Base * i,LocalTask* t) override {
////        if (getLinked()) getLinked()->
//                del_task_on_event(info,i,t);
//    }



    inline bool isLocalValid() { return isConnected() && m_link_valid; }

    virtual ~BaseDataLinkInOut() {}

    const std::string & getName() const { return m_name; }

    virtual bool isValid() const = 0;

    virtual const char * getType() { return "inout"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

protected:
    TaskInputsLinkOut m_task_input;
    bool m_link_valid;
};

class BaseDataListInput : public BaseLink, public BaseConnectableLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseLink(init) {}

    virtual ~BaseDataListInput() {}

    void add_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->add_task_on_event(info,i,t);
        }
    }

    void del_task_on_event(const std::type_info & info, Base * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->del_task_on_event(info,i,t);
        }
    }

    virtual const std::vector<BaseDataContainer*> & getLinked() const = 0;

    virtual bool isConnected(BaseDataContainer * l) = 0;

    void notify_deleted(BaseConnectable * l) override { disconnect(l); }

    virtual const char * getType() { return "list"; }

    virtual void save_connection(core::helper::TreeElement::SPtr root);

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

        doDisconnect(m_link);
    }

    long getNumberOfModification() const {
        if (m_link) return m_link->getNumberOfModification();
        return 0;
    }

    inline BaseDataContainer * getLinked() const override {
        return m_link;
    }

    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void doConnect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        doDisconnect(m_link);

        m_link = l;

        if (m_link) {
            T * value=NULL;
            m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void doDisconnect(BaseDataContainer * = NULL) override {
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

    void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        return NULL;
    }

    std::string getValueString() const {
        if (m_link) return m_link->getValueString();
        return std::string("");
    }

    inline const T & getValue() const {
//        return (*reinterpret_cast<const T*>(m_link->getValueVoid()));*
        return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

//    inline const T * getValuePtr() const {
//        if (m_link == NULL) return NULL;
////        return reinterpret_cast<const T*>(m_link->getValueVoid());
//        return (const T*) ((char *) m_link->getValueVoid() + m_cast_offset);
//    }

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

        doDisconnect(m_link);
    }


    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void doConnect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        doDisconnect(m_link);

        m_link = l;

        if (m_link) {
            T * value=NULL;
            m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this);
        }
    }

    void doDisconnect(BaseDataContainer * = NULL) override {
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

//    inline const T * getValuePtr() const {
//        if (m_link == NULL) return NULL;
////        return reinterpret_cast<const T*>(m_link->getValueVoid());
//        return ((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
//    }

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

    class InitLinkInout : public BaseLink::InitLink {
    public:
        const T & m_value;

        InitLinkInout(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseLink::InitLink(name,help,o)
        , m_value(v)
        {}
    };

    class InitLinkInoutValue : public BaseLink::InitLink {
    public:
        T m_value;

        InitLinkInoutValue(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseLink::InitLink(name,help,o)
        {}
    };

    DataLinkInOut(const InitLinkInout & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        init.m_owner->registerInOutputLink(this);
    }

    DataLinkInOut(const InitLinkInoutValue & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_caster(helper::CanCast::create(typeid(T)))
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        init.m_owner->registerInOutputLink(this);
    }

    virtual ~DataLinkInOut() {
        if (m_owner)
            m_owner->unregisterInOutputLink(this);

        doDisconnect(m_link);
    }

    const std::string & getName() const override {
        return this->m_name;
    }

    long getNumberOfModification() const override {
        if (m_link && m_link_valid) return m_link->getNumberOfModification();
        return this->m_modifications;
    }

    BaseDataContainer* getLinked() const override {
        return m_link;
    }

    bool canConnect(const std::type_info & l) override {
        return m_caster->canCast(l);
    }

    void doConnect(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canConnect(l->getTypeInfo())) return;
        doDisconnect(m_link);

        m_link = l;

        if (m_link) {
            bool was_valid = isValid();

            T * value=NULL;
            m_caster->doCast(l->getTypeInfo(),(void**) &value, (void*) l->getValueVoid());
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link_valid = true;
            this->m_modifications = m_link->getNumberOfModification();

            m_link->addListner(this);

            m_link->signal_modification.listen_start(&m_task_input,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_modification.do_notify_event((core::TaskEvent_Modification*)ev);
            });

            m_link->signal_validation.listen_start(&m_task_input,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_validation.do_notify_event((core::TaskEvent_DataValidation*)ev);
            });

            m_link->signal_invalidation.listen_start(&m_task_input,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_invalidation.do_notify_event((core::TaskEvent_DataInvalidation*)ev);
            });

            if (m_owner) m_owner->notify_connection(this);

            if (!was_valid && m_link->isValid()) this->signal_validation.notify_event(this);
            else if (was_valid && !m_link->isValid()) this->signal_invalidation.notify_event(this);
            this->signal_modification.notify_event(this);
        }
    }

    void doDisconnect(BaseDataContainer * = NULL) override {
        if (m_link) {
            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            this->m_modifications = m_link->getNumberOfModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;
            m_disconnectionState = true;
            m_link->delListner(this);

            m_link->signal_modification.listen_stop(&m_task_input);
            m_link->signal_validation.listen_stop(&m_task_input);
            m_link->signal_invalidation.listen_stop(&m_task_input);

            if (m_owner) m_owner->notify_disconnection(this);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    bool isConnected() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    std::string getValueString() const override {
        if (m_link && m_link_valid) return m_link->getValueString();

        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    bool isValid() const override {
        if (m_link && m_link_valid) return m_link->isValid();
        return this->m_valid;
    }

    void setValueString(const char * v) override {
        //nothing to do the value will never be saved here
        if (m_link && m_link_valid) {
            this->m_modifications = m_link->getNumberOfModification();
            this->m_valid = m_link->isValid();
        }

        m_link_valid = false;
        this->m_modifications++;

        std::string line(v);
        std::stringstream ss(line);
        ss >> this->m_value;
        endEdit();
    }

    void * beginEditVoid() override {
        //do not break link
        if (m_link && m_link_valid) {
//            std::cout << "COPY BEFORE VAL " << this->m_value << std::endl;
//            std::cout << "COPY BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));

//            std::cout << "COPY AFTER " << this->m_value << std::endl;

            this->m_modifications = m_link->getNumberOfModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }

        return &this->m_value;
    }

    const T & getValue() const {
        if (m_link && m_link_valid) {
            return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
        }

        return this->m_value;
    }

    const void * getValueVoid() const override {
        if (m_link && m_link_valid) {
            return reinterpret_cast<const T*>(m_link->getValueVoid());
        }

//        std::cout << "RETURN LOCAL VALUE" << this->m_value << std::endl;
        return &this->m_value;
    }

    T & beginEdit() {
        if (m_link && m_link_valid) {
//            std::cout << "BE BEFORE VAL " << this->m_value << std::endl;
//            std::cout << "BE BEFORE LINK " << *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset)) << std::endl;

            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));

//            std::cout << "BE AFTER " << this->m_value << std::endl;

            this->m_modifications = m_link->getNumberOfModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }
        return this->m_value;
    }

    void endEdit() override {
        this->m_modifications++;

        if (DataEvent_Validity(this) << this->m_value) this->validate();
        else this->invalidate();

        this->signal_modification.notify_event(this);
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer* m_link;
    helper::CanCast::UPtr m_caster;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
    int m_cast_offset;
    T m_value;
    long m_modifications;
};

template<>
inline std::string DataLinkInOut<std::string>::getValueString() const {
    return getValue();
}

template<>
inline void DataLinkInOut<std::string>::setValueString(const char * v) {
    beginEdit() = std::string(v);
    endEdit();
}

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
            doDisconnect(*it);
        }
    }

    bool isConnected() const override {
        return m_connectedLinks.size();
    }

    bool isConnected(BaseDataContainer * l) override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    const std::vector<BaseDataContainer*> & getLinked() const override { return m_connectedLinks; }

    void getConnected(std::vector<BaseConnectable *> & c) const override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            c.push_back(m_connectedLinks[i]);
        }
    }

    void doConnect(BaseDataContainer * l) override {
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

    void doDisconnect(BaseDataContainer * l) override {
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
