#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <memory>

#include <assist/core/model/BaseData.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/tasks/TaskRequirements.h>

namespace assist::core {

template<class T>
class DataLinkIn : public BaseDataLinkIn {
public:
    DataLinkIn(const BaseInitLink & init)
    : BaseDataLinkIn(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0) {}

    virtual ~DataLinkIn() {
        disconnect(m_link);
    }

    bool isValid() const {
        return m_link!=NULL && m_link->isValid();
    }

    long getNbModification() const {
        if (m_link) return m_link->getNbModification();
        return 0;
    }

    BaseDataSignal * getLinked() const override { return m_link; }

    bool canConnect(BaseConnectable * c) const override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    void connect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;
        if (!canConnect(l)) return;
        if (m_link) disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataLinkIn] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;
        m_link->allocator()->add_delete_callback(this,[this](){ disconnect(m_link); });
        signal_connection.notify_event(this,m_link);
    }

    void disconnect(BaseConnectable * c) override {
        if (c == NULL) return;

        if (m_link == c) {
            m_cast_offset = 0;

            m_link->allocator()->del_delete_callback(this);
            auto prev = m_link;
            m_link = NULL;
            signal_disconnection.notify_event(this,prev);
        } else {
            std::cerr << "[DataLinkIn] Disconnection to a link that is not connected " << c->getName() << std::endl;
        }
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    const void * getValueVoid() {
        if (m_link) return m_link->getValueVoid();
        return NULL;
    }

    std::string getValueString() const {
        if (m_link) return m_link->getValueString();
        return std::string("");
    }

    inline const T & getValue() const {
        return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

    inline const T * getValuePtr() const {
        if (m_link == NULL) return NULL;
        return (const T*) ((char *) m_link->getValueVoid() + m_cast_offset);
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    Allocator * allocator() override { return &m_deallocator; }

private:
    BaseDataSignal * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseInitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_nbevent(0) {}

    virtual ~DataLinkOut() {
        disconnect(m_link);
    }

    bool isValid() const { return m_link!=NULL && m_link->isValid(); }

    bool canConnect(BaseConnectable * c) const override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),l->getTypeInfo());
    }

    void connect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return ;
        if (!canConnect(l)) return;
        disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataLinkOut] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;
        m_link->allocator()->add_delete_callback(this,[this](){ disconnect(m_link); });
        signal_connection.notify_event(this,m_link);
    }

    void disconnect(BaseConnectable* l) override {
        if (l==NULL) return;
        if (m_link == l) {
            m_cast_offset = 0;

            m_link->allocator()->del_delete_callback(this);
            auto prev= m_link;
            m_link = NULL;
            signal_disconnection.notify_event(this,prev);
        } else {
            std::cerr << "[DataLinkOut] Disconnection to a link that is not connected " << l->getName() << std::endl;
        }
    }

    BaseDataSignal * getLinked() const override { return m_link; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    inline T & beginEdit() {
        return *(reinterpret_cast<T*>(m_link->beginEditVoid()));
    }

    inline const T & getValue() const {
        return *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
    }

   inline const T * getValuePtr() const {
       if (m_link == NULL) return NULL;
       return ((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
   }

    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        m_nbevent++;
        return m_link->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    unsigned getNbEvent() const override {
        return m_nbevent;
    }

    Allocator * allocator() override { return &m_deallocator; }

private:
    BaseDataSignal * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
    unsigned m_nbevent;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

template<class T>
class DataLinkInOut : public BaseDataLinkInOut {
public:
    DataLinkInOut(const InitLinkDefault<T> & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_value(init.m_value)
    {}

    DataLinkInOut(const InitLinkValue<T> & init)
    : BaseDataLinkInOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    , m_value(init.m_value)
    {}

    virtual ~DataLinkInOut() {
        disconnect(m_link);
    }

    const char * getName() const override {
        return this->m_name;
    }

    const char * getHelp() const override {
        return this->m_help;
    }

    long getNbModification() const override {
        if (m_link && m_link_valid) return m_link->getNbModification();
        return this->m_modifications;
    }

    BaseData * getLinked() const override { return m_link; }

    bool canConnect(BaseConnectable * c) const override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    void connect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;
        if (!canConnect(l)) return;
        if (m_link) disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataLinkInOut] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char *) m_link->getValueVoid() - (char*) value;

        m_link_valid = true;
        this->m_modifications = m_link->getNbModification();


        m_fwd_modification = m_link->add_callback([this](){
            m_link_valid = true;
            core::TaskEvent_Modification m(this);
            this->signal_modification.notify(&m);
        });

        m_fwd_validation = m_link->add_callback([this](){
             m_link_valid = true;
             core::TaskEvent_DataValidation m(this);
             this->signal_validation.notify(&m);
        });

        m_fwd_invalidation = m_link->add_callback([this](){
             m_link_valid = true;
            core::TaskEvent_DataInvalidation m(this);
             this->signal_invalidation.notify(&m);
        });

        m_link->allocator()->add_delete_callback(this,[this](){ disconnect(m_link); });

        update_validity();

        signal_modification.notify_event(this);
        signal_connection.notify_event(this,m_link);
    }

    void disconnect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;

        if (m_link==l) {
            this->m_value = *((const T*) ((char *) m_link->getValueVoid() + m_cast_offset));
            this->m_modifications = m_link->getNbModification();
            this->m_valid = m_link->isValid();
            m_link_valid = false;

            m_cast_offset = 0;

            m_link->del_callback(m_fwd_modification);
            m_link->del_callback(m_fwd_validation);
            m_link->del_callback(m_fwd_invalidation);

            m_link->allocator()->del_delete_callback(this);
            auto prev = m_link;
            m_link = NULL;
            update_validity();

            signal_disconnection.notify_event(this,prev);
        } else {
            std::cerr << "[DataLinkOut] Disconnection to a link that is not connected " << c->getName() << std::endl;
        }
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    std::string getValueString() const override {
        if (m_link && m_link_valid) return m_link->getValueString();

        std::ostringstream ss;
        ss << getValue();
        return ss.str();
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

    unsigned getNbEvent() const override {
        unsigned res = 0;
        res+=signal_modification.getNbEvent();
        res+=signal_validation.getNbEvent();
        res+=signal_invalidation.getNbEvent();
        res+=signal_connection.getNbEvent();
        res+=signal_disconnection.getNbEvent();
        return res;
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void copyVoidValueFromData(BaseData * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseData * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

    std::string getDefaultValueString() const override { return ""; }

    bool updateDataValid() override {
        if (m_link && m_link_valid) return m_link->isValid();
        return DataEvent_Validity(this) << m_value;
    }

    Allocator * allocator() override { return &m_deallocator; }

private:
    BaseData * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
    T m_value;
    size_t m_fwd_modification,m_fwd_validation,m_fwd_invalidation;
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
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
    {}

    virtual ~DataListInput() {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            m_connectedLinks[i]->allocator()->del_delete_callback(this);
        }
    }

    bool isConnected(BaseDataSignal * l) override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    const std::vector<BaseDataSignal*> & getLinked() const override { return m_connectedLinks; }

    void connect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;
        if(!canConnect(l)) return;
        if (isConnected(l)) return;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (! value) {
            std::cerr << "[DataListInput] Error cannot cast " << core::helper::NameDecoder::decodeClassName(l->getTypeInfo()) << " to " << core::helper::NameDecoder::decodeClassName(typeid(T)) << std::endl;
            return;
        }
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        l->allocator()->add_delete_callback(this,[this,l]() { disconnect(l); });

        signal_connection.notify_event(this,l);
    }

    void disconnect(BaseConnectable * c) override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                m_castOffset.erase(m_castOffset.begin()+i);

                l->allocator()->del_delete_callback(this);
                signal_disconnection.notify_event(this,l);
                return;
            }
        }

        std::cerr << "[DataListInput] Disconnection to a link that is not connected " << l->getName() << std::endl;
    }

    bool canConnect(BaseConnectable * c) const override {
        auto l = dynamic_cast<BaseDataSignal*>(c);
        if (l==NULL) return false;
        return core::helper::AbiCast::can_dynamic_cast(l->getTypeInfo(),typeid(T));
    }

    inline InternalDataContainer & internalData() override { return m_internalData; }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    unsigned size() const { return m_connectedLinks.size(); }

    const T & getValue(unsigned id) const {
        return *((const T*) ((char *) m_connectedLinks[id]->getValueVoid() + m_castOffset[id]));
    }

    Allocator * allocator() override { return &m_deallocator; }

protected:
    std::vector<BaseDataSignal*> m_connectedLinks;
    std::vector<unsigned> m_castOffset;
    InternalDataContainer m_internalData;

    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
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
