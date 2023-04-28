#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {



class BaseDataLinkContainer : public BaseDataContainer, public virtual BaseDataLink {
public:

    virtual const std::string & getName() const = 0;

    virtual std::string getHelp() const = 0;

    virtual BaseLinkContainer * getOwner() const = 0;
};

//this class is to add the init constructor for dataout
template<class T>
class DataLinkContainer : public BaseDataLinkContainer {
public:

    class InitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;
        T m_value;

        InitData(DataLinkContainer<T> *, const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o)
        , m_value(v){}

        InitData(DataLinkContainer<T> *, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
    };

    DataLinkContainer(const InitData & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

    const std::string & getName() const { return m_name; }

    std::string getHelp() const { return m_help; }

    BaseLinkContainer * getOwner() const { return m_owner; }

private:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;
};


template<class T>
class DataOut : public DataLinkContainer<T>, public DataListener {
public:

    DataOut(const typename DataLinkContainer<T>::InitData & init)
    : BaseDataLink(BaseLink::InitLink(init.m_name,init.m_help,init.m_owner))
    , DataLinkContainer<T>(init)
    , m_internalData(this)
    , m_value(init.m_value)
    , m_link(NULL) {
        init.m_owner->registerOutputData(this);
    }

    virtual ~DataOut() {}

    bool isConnected() override { return true; }

    bool canConnect(BaseDataContainer * l) override {
        return dynamic_cast<DataNode<T>*>(l);
    }

    void connect(BaseDataContainer * l) override {
        m_link = dynamic_cast<DataNode<T>*>(l);
        if (m_link) {
            m_link->addListener(this);
        }
//        m_link->setValue(m_value);

    }

    BaseDataContainer * getLinked() const override {
        return m_link;
    }

    void disconnect() override {
//        if (m_link) {
//            m_value = m_link->getValue();
//        }
        m_link = NULL;
    }

    void linkDeleted() override {
//        if (m_link) this->m_listener.erase(m_link);
        m_link = NULL;
    }

    long getNumberOfModification() const {
        if (m_link) return m_link->getNumberOfModification();
        return this->m_modifications;
    }

    void notify_data_change() override {}

    void notify_data_deleted() override {
        std::cout << "DATA DELETE" << std::endl;
        disconnect();
    }

    const std::type_info & getTypeInfo() const override { return typeid(T); }

    InternalDataContainer & internalData() override { return m_internalData; }


    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    void * getValueVoid() {
        if (m_link) return m_link;

        return &m_value;
    }

    inline T & beginEdit() {
        if (m_link) return m_link->beginEdit();
        return m_value;
    }

    inline const T & getValue() const {
        if (m_link) return m_link->getValue();
        return m_value;
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        if (m_link) {
            m_link->endEdit();
            this->notify_listeners();
            return;
        }

        EndDataEdit edit;
        edit<<m_value;//notify the value that it has been edited

        if (edit.notify_listeners)
            this->notify_listeners();

        if (edit.count_modifications)
            this->modify_data();

        std::cout << "LISTENERS = " << this->m_listener.size() << std::endl;
    }

private:
    InternalDataContainer m_internalData;
    T m_value;
    BaseTDataContainer<T> * m_link;

};

}


namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
