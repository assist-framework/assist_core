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

//    virtual bool isValid() const = 0;

    virtual void getDataInputs(std::vector<core::BaseDataContainer *> &) const = 0;

    virtual void getDataOutputs(std::vector<core::BaseDataContainer *> &) const = 0;

};

class BaseDataLinkIn : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init) {
        init.m_owner->registerInputLink(this);
    }

    virtual ~BaseDataLinkIn() {}

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        std::vector<BaseConnectable*> connected;
        getInputs(connected);

        for (unsigned c=0;c<connected.size();c++)
            connected[c]->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        std::vector<BaseConnectable*> connected;
        getInputs(connected);

        for (unsigned c=0;c<connected.size();c++)
            connected[c]->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "in"; }

    void notify_deleted(BaseConnectable * l) override { delInput(l); }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkIn> createShared() {
        return std::shared_ptr<BaseDataLinkIn>(this,ReleaseLinkDestroy);
    }
};

class BaseDataLinkOut : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {
        init.m_owner->registerOutputLink(this);
    }

    virtual ~BaseDataLinkOut() {}

    void add_task_on_event(const std::type_info & /*info*/, BaseConnectable * /*i*/,LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->add_task_on_event(info,i,t);
    }

    void del_task_on_event(const std::type_info & /*info*/, BaseConnectable * /*i*/,LocalTask* /*t*/) override {
//        std::vector<BaseConnectable*> connected;
//        getOutputs(connected);

//        for (unsigned c=0;c<connected.size();c++)
//            connected[c]->del_task_on_event(info,i,t);
    }

    virtual const char * getType() { return "out"; }

    void notify_deleted(BaseConnectable * l) override { delOutput(l); }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkOut> createShared() {
        return std::shared_ptr<BaseDataLinkOut>(this,ReleaseLinkDestroy);
    }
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
        virtual void clearLinkFromTasks(BaseConnectable* ) {}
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
    {
        init.m_owner->registerInOutputLink(this);
    }

    inline bool isLocalValid() { return hasInput() && m_link_valid; }

    virtual ~BaseDataLinkInOut() {}

    const std::string & getName() const { return m_name; }

    virtual const char * getType() { return "inout"; }

    void notify_deleted(BaseConnectable * l) override {
        delInput(l);
        delOutput(l);
    }

    virtual BaseDataContainer * getLinked() const = 0;

    std::shared_ptr<BaseDataLinkInOut> createShared() {
        return std::shared_ptr<BaseDataLinkInOut>(this,ReleaseLinkDestroy);
    }

protected:
    TaskInputsLinkOut m_task_input;
    bool m_link_valid;
};

class BaseDataListInput : public BaseLink, public BaseConnectableLink, public DeleteListener {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseLink(init) {
        init.m_owner->registerListInput(this);
    }

    virtual ~BaseDataListInput() {}

    void add_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->add_task_on_event(info,i,t);
        }
    }

    void del_task_on_event(const std::type_info & info, BaseConnectable * i,LocalTask* t) override {
        for (auto it = getLinked().cbegin();it!=getLinked().cend();it++) {
            (*it)->del_task_on_event(info,i,t);
        }
    }

    virtual const std::vector<BaseDataContainer*> & getLinked() const = 0;

    void notify_deleted(BaseConnectable * l) override { delInput(l); }

    virtual const char * getType() { return "list"; }

    virtual bool isConnected(BaseDataContainer * l) = 0;

    std::shared_ptr<BaseDataListInput> createShared() {
        return std::shared_ptr<BaseDataListInput>(this,ReleaseLinkDestroy);
    }
};

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    typedef std::shared_ptr<DataLinkIn<T> > SPtr;
    typedef std::weak_ptr<DataLinkIn<T> > WPtr;

    DataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    {}

    virtual ~DataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);

        delInput(m_link);
    }

    bool isValid() const {
        return m_link!=NULL && m_link->isValid();
    }

    long getNbModification() const {
        if (m_link) return m_link->getNbModification();
        return 0;
    }

    BaseDataContainer * getLinked() const override { return m_link; }

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    void getDataInputs(std::vector<core::BaseDataContainer *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getDataOutputs(std::vector<core::BaseDataContainer *> & ) const override {}

    bool canAddInput(BaseConnectable * l) override {
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addDataInput(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delInput(m_link);

        m_link = l;

        if (m_link) {
            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>((void*) l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }

            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this,m_link);
        }
    }

    void addDataOutput(BaseDataContainer * ) override {}

    void delDataInput(BaseDataContainer * = NULL) override {
        if (m_link) {
            m_cast_offset = 0;
            m_disconnectionState = true;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    void delDataOutput(BaseDataContainer * = NULL) override {}

    inline bool hasInput() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

    inline bool hasOutput() const override { return false; }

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

    bool isConnected() const { return m_link != NULL; }

private:
    BaseDataContainer * m_link;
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
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    , m_nbevent(0)
    {

    }

    virtual ~DataLinkOut() {
        if (m_owner)
            m_owner->unregisterOutputLink(this);

        delOutput(m_link);
    }

    bool isValid() const { return m_link!=NULL && m_link->isValid(); }

    void getInputs(std::vector<BaseConnectable *> & ) const override {}

    void getOutputs(std::vector<BaseConnectable *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getDataInputs(std::vector<core::BaseDataContainer *> &) const override {}

    void getDataOutputs(std::vector<core::BaseDataContainer *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    bool canAddInput(BaseConnectable * ) override { return false; }

    bool canAddOutput(BaseConnectable * l) override {
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    void addDataInput(BaseDataContainer * ) override {}

    void addDataOutput(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canAddOutput(l)) return;
        delOutput(m_link);

        m_link = l;

        if (m_link) {
            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this,m_link);
        }
    }

    void delDataInput(BaseDataContainer * = NULL) override {}

    void delDataOutput(BaseDataContainer * =  NULL) override {
        if (m_link) {
            m_cast_offset = 0;
            m_disconnectionState = true;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    bool hasInput() const override { return false; }

    bool hasOutput() const override {
        return (!m_disconnectionState) && (getLinked() != NULL);
    }

    BaseDataContainer * getLinked() const override { return m_link; }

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
        m_nbevent++;
        return m_link->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    bool isConnected() const { return m_link != NULL; }

    unsigned getNbEvent(BaseConnectable * c) const override {
        if (c == getLinked()) return m_nbevent;
        else return 0;
    }

private:
    BaseDataContainer * m_link;
    InternalDataContainer m_internalData;
    bool m_disconnectionState;
    int m_cast_offset;
    unsigned m_nbevent;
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
    , m_internalData(this)
    , m_disconnectionState(false)
    , m_cast_offset(0)
    , m_value(init.m_value)
    , m_modifications(0)
    {

    }

    DataLinkInOut(const InitLinkInoutValue & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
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

        delDataInput(m_link);
    }

    const std::string & getName() const override {
        return this->m_name;
    }

    long getNbModification() const override {
        if (m_link && m_link_valid) return m_link->getNbModification();
        return this->m_modifications;
    }

    bool isConnected() const {
        return m_link != NULL;
    }

    BaseDataContainer* getLinked() const override {
        return m_link;
    }

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    void getDataInputs(std::vector<core::BaseDataContainer *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    void getDataOutputs(std::vector<core::BaseDataContainer *> &) const override {}

    bool canAddInput(BaseConnectable * l) override {
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addDataOutput(BaseDataContainer * ) override {}

    void addDataInput(BaseDataContainer * l) override {
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delDataInput(m_link);

        m_link = l;

        if (m_link) {
            bool was_valid = isValid();

            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }

            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link_valid = true;
            this->m_modifications = m_link->getNbModification();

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

            if (m_owner) m_owner->notify_connection(this,m_link);

            if (!was_valid && m_link->isValid()) this->signal_validation.notify_event(this);
            else if (was_valid && !m_link->isValid()) this->signal_invalidation.notify_event(this);
            this->signal_modification.notify_event(this);
        }
    }

    void delDataInput(BaseDataContainer * = NULL) override {
        if (m_link) {
            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;
            m_disconnectionState = true;
            m_link->delListner(this);

            m_link->signal_modification.listen_stop(&m_task_input);
            m_link->signal_validation.listen_stop(&m_task_input);
            m_link->signal_invalidation.listen_stop(&m_task_input);

            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
            m_disconnectionState = false;
        }
    }

    void delDataOutput(BaseDataContainer * = NULL) override {}

    bool hasOutput() const override { return false; }

    bool hasInput() const override {
        return (!m_disconnectionState) && m_link != NULL;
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
            this->m_modifications = m_link->getNbModification();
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

            this->m_modifications = m_link->getNbModification();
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

            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid=false;
        }
        return this->m_value;
    }

    unsigned getNbEvent(BaseConnectable * c) const override {
        for (auto sig=getOutputSignals().cbegin();sig!=getOutputSignals().cend();sig++) {
            auto it = (*sig)->getExecMap().find(c);
            if (it == (*sig)->getExecMap().cend()) return 0;
            unsigned res = 0;
            for (unsigned i=0;i<it->second.size();i++) {
                res += it->second[i]->getNbExec();
            }
            return res;
        }

        return 0;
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

    void copyVoidValueFromData(BaseDataContainer * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseDataContainer * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataContainer* m_link;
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
    {}

    virtual ~DataListInput() {
        if (m_owner)
            m_owner->unregisterListInput(this);

        std::vector<BaseDataContainer*> connected = m_connectedLinks;
        for (auto it=connected.cbegin();it!=connected.cend();it++) {
            delDataInput(*it);
        }
    }

    bool hasInput() const override {
        return m_connectedLinks.size();
    }

    bool hasOutput() const override { return false; }

    bool isConnected(BaseDataContainer * l) {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    const std::vector<BaseDataContainer*> & getLinked() const { return m_connectedLinks; }

    void getInputs(std::vector<BaseConnectable *> & c) const override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            c.push_back(m_connectedLinks[i]);
        }
    }

    void getOutputs(std::vector<BaseConnectable *> & ) const override {}

    void addDataInput(BaseDataContainer * l) override {
        if (l==NULL) return;
        if(!canAddInput(l)) return;
        if (isConnected(l)) return;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            return;
        }
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        l->addListner(this);
        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        if (m_owner) m_owner->notify_connection(this,l);
    }

    void addDataOutput(BaseDataContainer * ) override {}

    void delDataInput(BaseDataContainer * l) override {
        if(!l) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                l->delListner(this);

                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                m_castOffset.erase(m_castOffset.begin()+i);

                if (m_owner) m_owner->notify_disconnection(this,l);
                break;
            }
        }
    }

    void delDataOutput(BaseDataContainer * ) override {}

    bool canAddInput(BaseConnectable * l) override {
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    bool canAddOutput(BaseConnectable * ) override {
        return false;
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
