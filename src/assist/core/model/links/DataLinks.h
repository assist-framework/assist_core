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



class BaseDataLinkContainer : public virtual BaseDataContainer {
public:

    class InitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;

        InitData(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
    };

    virtual const std::string & getName() const = 0;

    virtual std::string getHelp() const = 0;

    virtual BaseLinkContainer * getOwner() const = 0;

};

//this class is to add the init constructor for dataout
template<class T>
class DataLinkContainer : public BaseDataLinkContainer {
public:

    class TInitData : public BaseDataLinkContainer::InitData {
    public:
        T m_value;

        TInitData(const T & v, const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseDataLinkContainer::InitData(name,help,o)
        , m_value(v){}

        TInitData(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : BaseDataLinkContainer::InitData(name,help,o) {}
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
class DataOut : public BaseTDataContainer<T>, public virtual DataLinkContainer<T> {
public:

    DataOut(const BaseDataLinkContainer::InitData & init)
    : DataLinkContainer<T>(init)
    , BaseTDataContainer<T>()
    , m_internalData(this) {
        init.m_owner->registerOutputData(this);
    }

    DataOut(const typename DataLinkContainer<T>::TInitData & init)
    : DataLinkContainer<T>(init)
    , BaseTDataContainer<T>(init.m_value)
    , m_internalData(this) {
        init.m_owner->registerOutputData(this);
    }

    virtual ~DataOut() {}

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    InternalDataContainer & internalData() override { return m_internalData; }

private:
    InternalDataContainer m_internalData;

};

}


namespace assist {

template<class T>
using DataOut=core::DataOut<T>;

}
