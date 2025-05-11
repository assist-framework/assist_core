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
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/TaskPolicy.h>

namespace assist::core {

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    typedef std::shared_ptr<DataLinkIn<T> > SPtr;
    typedef std::weak_ptr<DataLinkIn<T> > WPtr;

    DataLinkIn(const BaseInitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    {
        init.m_owner->registerInputLink(createShared());
    }

    virtual ~DataLinkIn() {
        if (m_owner)
            m_owner->unregisterInputLink(this);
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

    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delInput(m_link);

        m_link = l;

        if (m_link) {
            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "[DataLinkIn] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }

            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this,m_link);
        }
    }

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * = NULL) override {
        if (m_link) {
            m_cast_offset = 0;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
        }
    }

    void delOutput(BaseConnectable * = NULL) override {}

    inline bool hasInput() const override {
        return (getLinked() != NULL);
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

    std::shared_ptr<BaseDataLinkIn> createShared() {
        return std::shared_ptr<BaseDataLinkIn>(this,[](DataLinkIn* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handeled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supoosed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();

            l->delInput(l->m_link);

            l->m_owner = NULL;
        });
    }

private:
    BaseDataContainer * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;

};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    typedef std::shared_ptr<DataLinkOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkOut<T> > WPtr;

    DataLinkOut(const BaseInitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_nbevent(0)
    {
        init.m_owner->registerOutputLink(createShared());
    }

    virtual ~DataLinkOut() {
        if (m_owner)
            m_owner->unregisterOutputLink(this);
    }

    bool isValid() const { return m_link!=NULL && m_link->isValid(); }

    void getInputs(std::vector<BaseConnectable *> & ) const override {}

    void getOutputs(std::vector<BaseConnectable *> & c) const override {
        if (m_link) c.push_back(m_link);
    }

    bool canAddInput(BaseConnectable * ) override { return false; }

    bool canAddOutput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    void addInput(BaseConnectable * ) override {}

    void addOutput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return ;
        if (!canAddOutput(l)) return;
        delOutput(m_link);

        m_link = l;

        if (m_link) {
            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "[DataLinkOut] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }
            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link->addListner(this);
            if (m_owner) m_owner->notify_connection(this,m_link);
        }
    }

    void delInput(BaseConnectable * = NULL) override {}

    void delOutput(BaseConnectable* =  NULL) override {
        if (m_link) {
            m_cast_offset = 0;
            m_link->delListner(this);
            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
        }
    }

    bool hasInput() const override { return false; }

    bool hasOutput() const override {
        return getLinked() != NULL;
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

    std::shared_ptr<BaseDataLinkOut> createShared() {
        return std::shared_ptr<BaseDataLinkOut>(this,[](DataLinkOut* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handeled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supoosed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();

            l->delOutput(l->m_link);

            l->m_owner = NULL;
        });
    }

private:
    BaseDataContainer * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
    unsigned m_nbevent;
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut {
public:

    typedef std::shared_ptr<DataLinkInOut<T> > SPtr;
    typedef std::weak_ptr<DataLinkInOut<T> > WPtr;

    DataLinkInOut(const TInitLinkRef<T> & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        init.m_owner->registerInOutputLink(createShared());
    }

    DataLinkInOut(const TInitLinkVal<T> & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        init.m_owner->registerInOutputLink(createShared());
    }

    virtual ~DataLinkInOut() {
        if (m_owner)
            m_owner->unregisterInOutputLink(this);
    }

    const std::string & getName() const override {
        return this->m_name;
    }

    const std::string & getHelp() const override {
        return this->m_help;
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

    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    bool canAddOutput(BaseConnectable * ) override { return false; }

    void addOutput(BaseConnectable * ) override {}

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return;
        if (!canAddInput(l)) return;
        delInput(m_link);

        m_link = l;

        if (m_link) {
            bool was_valid = isValid();

            const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
            if (! value) {
                std::cerr << "[DataLinkInOut] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
                m_link = NULL;
                return;
            }

            m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

            m_link_valid = true;
            this->m_modifications = m_link->getNbModification();

            m_link->addListner(this);

            m_link->signal_modification.listen_start(&m_task_forward,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_modification.do_notify_event((core::TaskEvent_Modification*)ev);
            });

            m_link->signal_validation.listen_start(&m_task_forward,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_validation.do_notify_event((core::TaskEvent_DataValidation*)ev);
            });

            m_link->signal_invalidation.listen_start(&m_task_forward,[this](core::TaskEvent* ev){
                m_link_valid = true;
                this->signal_invalidation.do_notify_event((core::TaskEvent_DataInvalidation*)ev);
            });

            if (m_owner) m_owner->notify_connection(this,m_link);

            if (!was_valid && m_link->isValid()) this->signal_validation.notify_event(this);
            else if (was_valid && !m_link->isValid()) this->signal_invalidation.notify_event(this);
            this->signal_modification.notify_event(this);
        }
    }

    void delInput(BaseConnectable * /*l*/) override {
        if (m_link) {
            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;
            m_link->delListner(this);

            m_link->signal_modification.listen_stop(&m_task_forward);
            m_link->signal_validation.listen_stop(&m_task_forward);
            m_link->signal_invalidation.listen_stop(&m_task_forward);

            if (m_owner) m_owner->notify_disconnection(this,m_link);
            m_link = NULL;
        }
    }

    void delOutput(BaseConnectable * = NULL) override {}

    bool hasOutput() const override { return false; }

    bool hasInput() const override {
        return m_link != NULL;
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

    void copyVoidValueFromData(BaseParams * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseParams * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    std::string getDefaultValueString() const { return ""; }

    std::shared_ptr<BaseDataLinkInOut> createShared() {
        return std::shared_ptr<BaseDataLinkInOut>(this,[](DataLinkInOut* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handeled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supoosed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();

            l->delInput(l->m_link);

            l->m_owner = NULL;
        });
    }

private:
    BaseDataContainer* m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
    T m_value;
    long m_modifications;
    TaskInputs_Forward m_task_forward;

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

    DataListInput(const BaseInitLink & init)
    : BaseDataListInput(init)
    , m_internalData(this)
    {
        init.m_owner->registerListInput(createShared());
    }

    virtual ~DataListInput() {
        if (m_owner)
            m_owner->unregisterListInput(this);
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

    void addInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return;
        if(!canAddInput(l)) return;
        if (isConnected(l)) return;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataListInput] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            return;
        }
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        l->addListner(this);
        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        if (m_owner) m_owner->notify_connection(this,l);
    }

    void addOutput(BaseConnectable * ) override {}

    void delInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return;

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

    void delOutput(BaseConnectable * ) override {}

    bool canAddInput(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataContainer*>(c);
        if (l==NULL) return false;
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

    std::shared_ptr<BaseDataListInput> createShared() {
        return std::shared_ptr<BaseDataListInput>(this,[](DataListInput* l) {
            //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
            //The destruction of the pointer is supposed to be handeled by the component who created it
            //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
            //until the link is registered to the component it is supoosed to be valid
            //most of the time the pointer is a class member of this component
            l->notify_delete_to_listeners();

            std::vector<BaseDataContainer*> connected = l->m_connectedLinks;
            for (auto it=connected.cbegin();it!=connected.cend();it++) {
                l->delInput(*it);
            }

            l->m_owner = NULL;
        });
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
