#pragma once

#include <string>
#include <iostream>
#include <typeinfo>
#include <cmath>
#include <iostream>
#include <sstream>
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

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    virtual ~DataLinkIn() {
        destroySentinelle();
        disconnect(m_link);
    }

    bool isValid() const override {
        return m_link!=NULL && m_link->isValid();
    }

    long getNbModification() const {
        if (m_link) return m_link->getNbModification();
        return 0;
    }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    BaseDataSignal * getLinked() const override { return m_link; }

    bool canConnect(BaseDataSignal *l, std::stringstream *err = nullptr) const override {
        if (l == nullptr) {
            if (err) *err << "Connection failed: target signal pointer is null.";
            return false;
        }

        if (!can_validate_input_path(l,err))
            return false;

        if (!core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(), l->getDataTypeInfo())) {
            if (err) *err << "Connection failed: incompatible data types ("
                     << l->getDataTypeInfo()
                     << " -> "
                     << getDataTypeInfo()
                     << ").";
            return false;
        }

        return true;
    }

    void connect(BaseDataSignal * l) override {
        if (isConnected(l)) return;
        if (! canConnect(l)) return;
        validate_input_path(l);

        if (m_link) disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (! value) {
            std::cerr << "[DataLinkIn] Error cannot cast " << l->getDataTypeInfo()
                      << " to " << typeid(T) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char*) value - (char *) m_link->getValueVoid();
        m_link->add_delete_callback(this,[this](){ disconnect(m_link); });
        signal_connection.notify_event(this,m_link);
    }

    void disconnect(BaseDataSignal * l) override {
        if (l == NULL) return;

        if (m_link == l) {
            m_cast_offset = 0;

            m_link->del_delete_callback(this);
            auto prev = m_link;
            m_link = NULL;
            signal_disconnection.notify_event(this,prev);
        } else {
            std::cerr << "[DataLinkIn] Disconnection to a link that is not connected " << l->getName() << std::endl;
        }
    }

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

private:
    BaseDataSignal * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
};

template<class T>
class DataLinkOut : public BaseDataLinkOut {
public:
    DataLinkOut(const BaseInitLink & init)
    : BaseDataLinkOut(init)
    , m_link(NULL)
    , m_internalData(this)
    , m_cast_offset(0)
    {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    virtual ~DataLinkOut() {
        destroySentinelle();
        disconnect(m_link);
    }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    bool isValid() const override { return m_link!=NULL && m_link->isValid(); }

    bool canConnect(BaseDataSignal *l, std::stringstream *err = nullptr) const override {
        if (l == nullptr) {
            if (err) *err << "Connection failed: target signal pointer is null.";
            return false;
        }

        if (!can_validate_output_path(l,err))
            return false;

        if (!core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(), l->getDataTypeInfo())) {
            if (err) *err << "Connection failed: incompatible data types ("
                          << getDataTypeInfo()
                          << " -> "
                          << l->getDataTypeInfo()
                          << ").";
            return false;
        }

        return true;
    }

    void connect(BaseDataSignal * l) override {
        if (isConnected(l)) return;
        if (! canConnect(l)) return;
        validate_output_path(l);

        disconnect(m_link);

        m_link = l;

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (! value) {
            std::cerr << "[DataLinkOut] Error cannot cast " << l->getDataTypeInfo()
                      << " to " << typeid(T) << std::endl;
            m_link = NULL;
            return;
        }

        m_cast_offset = (char*) value - (char *) m_link->getValueVoid();
        m_link->add_delete_callback(this,[this](){ disconnect(m_link); });
        signal_connection.notify_event(this,m_link);
    }

    void disconnect(BaseDataSignal* l) override {
        if (l==NULL) return;
        if (m_link == l) {
            m_cast_offset = 0;

            m_link->del_delete_callback(this);
            auto prev= m_link;
            m_link = NULL;
            signal_disconnection.notify_event(this,prev);
        } else {
            std::cerr << "[DataLinkOut] Disconnection to a link that is not connected " << l->getName() << std::endl;
        }
    }

    BaseDataSignal * getLinked() const override { return m_link; }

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

    template<class U = T, std::enable_if_t<std::is_copy_assignable<U>::value, int> = 0>
    void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        return m_link->endEdit();
    }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    BaseDataSignal * m_link;
    InternalDataContainer m_internalData;
    int m_cast_offset;
};

template<class T>
class DataLinkInOut : public virtual BaseDataLinkInOut, public virtual ConnectableData<T> {
public:
    DataLinkInOut(const InitLinkDefault<T> & init)
    : BaseLink(init)
    , BaseDataLinkInOut(init)
    , TBaseData<T>()
    , m_internalData(this)
    {}

    DataLinkInOut(InitLinkValue<T> && init)
    : BaseLink(init)
    , BaseDataLinkInOut(init)
    , TBaseData<T>(init.m_value)
    , ConnectableData<T>(std::move(init.m_value))
    , m_internalData(this)
    {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataLinkInOut() { destroySentinelle(); }

    const char * getName() const override { return this->m_name; }

    const char * getHelp() const override { return this->m_help; }

    InternalDataContainer & internalData() override { return m_internalData; }

    bool isConnected(const BaseDataSignal * l) const override { return ConnectableData<T>::isConnected(l); }

    bool isValid() const override { return ConnectableData<T>::isValid(); }

private:
    InternalDataContainer m_internalData;
};

template<class T>
class DataListInput : public BaseDataListInput {
public:
    typedef std::shared_ptr<DataListInput<T> > SPtr;
    typedef std::weak_ptr<DataListInput<T> > WPtr;

    DataListInput(const BaseInitLink & init)
    : BaseDataListInput(init)
    , m_internalData(this)
    {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataListInput() {
        destroySentinelle();
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            m_connectedLinks[i]->del_delete_callback(this);
        }
    }

    bool isConnected(const BaseDataSignal * l) const override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    const std::vector<BaseDataSignal*> & getLinked() const override { return m_connectedLinks; }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    void connect(BaseDataSignal * l) override {
        if (isConnected(l)) return;
        if (! canConnect(l)) return;
        validate_input_path(l);

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (! value) {
            std::cerr << "[DataListInput] Error cannot cast " << l->getDataTypeInfo()
                      << " to " << typeid(T) << std::endl;
            return;
        }
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        l->add_delete_callback(this,[this,l]() { disconnect(l); });

        signal_connection.notify_event(this,l);
    }

    void disconnect(BaseDataSignal * l) override {
        if (l==NULL) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                m_castOffset.erase(m_castOffset.begin()+i);

                l->del_delete_callback(this);
                signal_disconnection.notify_event(this,l);
                return;
            }
        }

        std::cerr << "[DataListInput] Disconnection to a link that is not connected " << l->getName() << std::endl;
    }

    bool canConnect(BaseDataSignal *l, std::stringstream *err = nullptr) const override {
        if (l == nullptr) {
            if (err) *err << "Connection failed: source signal pointer is null.";
            return false;
        }

        if (!can_validate_input_path(l,err))
            return false;

        if (!core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo())) {
            if (err) *err << "Connection failed: incompatible data types ("
                          << l->getDataTypeInfo()
                          << " -> "
                          << typeid(T)
                          << ").";
            return false;
        }

        return true;
    }

    inline InternalDataContainer & internalData() override { return m_internalData; }

    unsigned size() const { return m_connectedLinks.size(); }

    const T & getValue(unsigned id) const {
        return *((const T*) ((char *) m_connectedLinks[id]->getValueVoid() + m_castOffset[id]));
    }

    struct const_iterator {
        const_iterator(DataListInput const * o, size_t i) : owner(o), index(i) {}

        inline const_iterator& operator++() { ++index; return *this; }
        inline T const& operator*() const { return owner->getValue(index); }
        inline bool operator==(const_iterator const& o) { return index == o.index; }
        inline bool operator!=(const_iterator const& o) { return !(index == o.index); }

    private:
        DataListInput const* owner;
        size_t index;
    };

    const_iterator begin() const { return const_iterator(this, 0); }
    const_iterator end() const { return const_iterator(this, size()); }

protected:
    std::vector<BaseDataSignal*> m_connectedLinks;
    std::vector<unsigned> m_castOffset;
    InternalDataContainer m_internalData;
};


template<class T>
class DataListOutput : public BaseDataListOutput {
public:
    typedef std::shared_ptr<DataListOutput<T> > SPtr;
    typedef std::weak_ptr<DataListOutput<T> > WPtr;

    DataListOutput(const BaseInitLink & init)
    : BaseDataListOutput(init)
        , m_internalData(this)
    {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    virtual ~DataListOutput() {
        destroySentinelle();
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            m_connectedLinks[i]->del_delete_callback(this);
        }
    }

    bool isConnected(const BaseDataSignal * l) const override {
        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) return true;
        }

        return false;
    }

    const std::vector<BaseDataSignal*> & getLinked() const override { return m_connectedLinks; }

    const std::type_info& getDataTypeInfo() const override { return typeid(T); }

    void connect(BaseDataSignal * l) override {
        if (isConnected(l)) return;
        if (! canConnect(l)) return;
        validate_output_path(l);

        const T * value=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo());
        if (! value) {
            std::cerr << "[DataListInput] Error cannot cast " << l->getDataTypeInfo()
                      << " to " << typeid(T) << std::endl;
            return;
        }
        unsigned cast_offset = (char *) l->getValueVoid() - (char*) value;

        m_connectedLinks.push_back(l);
        m_castOffset.push_back(cast_offset);

        l->add_delete_callback(this,[this,l]() { disconnect(l); });

        signal_connection.notify_event(this,l);
    }

    void disconnect(BaseDataSignal * l) override {
        if (l==NULL) return;

        for (unsigned i=0;i<m_connectedLinks.size();i++) {
            if (m_connectedLinks[i] == l) {
                m_connectedLinks.erase(m_connectedLinks.begin()+i);
                m_castOffset.erase(m_castOffset.begin()+i);

                l->del_delete_callback(this);
                signal_disconnection.notify_event(this,l);
                return;
            }
        }

        std::cerr << "[DataListInput] Disconnection to a link that is not connected " << l->getName() << std::endl;
    }

    bool canConnect(BaseDataSignal *l, std::stringstream *err = nullptr) const override {
        if (l == nullptr) {
            if (err) *err << "Connection failed: source signal pointer is null.";
            return false;
        }

        if (!can_validate_output_path(l,err))
            return false;

        if (!core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getDataTypeInfo())) {
            if (err) *err << "Connection failed: incompatible data types ("
                     << l->getDataTypeInfo()
                     << " -> "
                     << typeid(T)
                     << ").";
            return false;
        }

        return true;
    }

    inline InternalDataContainer & internalData() override { return m_internalData; }

    unsigned size() const { return m_connectedLinks.size(); }

    const T & getValue(unsigned id) const {
        return *((const T*) ((char *) m_connectedLinks[id]->getValueVoid() + m_castOffset[id]));
    }

    inline T & beginEdit(unsigned id) {
        return *((T*) ((char *) m_connectedLinks[id]->getValueVoid() + m_castOffset[id]));
    }

    void endEdit(unsigned id) {
        return m_connectedLinks[id]->endEdit();
    }

    struct iterator {
        iterator(DataListOutput * o, size_t i) : owner(o), index(i) {}

        inline iterator& operator++() { ++index; return *this; }
        inline T & operator*() { return owner->getValue(index); }
        inline T const& operator*() const { return owner->getValue(index); }
        inline bool operator==(iterator const& o) { return index == o.index; }
        inline bool operator!=(iterator const& o) { return !(index == o.index); }

    private:
        DataListOutput * owner;
        size_t index;
    };

    iterator begin() { return const_iterator(this, 0); }
    iterator end() { return const_iterator(this, size()); }

protected:
    std::vector<BaseDataSignal*> m_connectedLinks;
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

template<class T>
using DataListOutput=core::DataListOutput<T>;

}
