#pragma once

#include <assist/core/model/Base.h>

namespace assist::core {

class InternalDataOwner;
class DataContainer;
class BaseData;
template<class T>
class Data;

class BaseInitData {
public:
    const std::string m_name;
    const std::string m_help;
    DataContainer * m_owner;

    BaseInitData(const std::string & name, const std::string & help, DataContainer * o)
    : m_name(name)
    , m_help(help)
    , m_owner(o) {}
};


template<class T>
class InitDataValue : public BaseInitData {
public:
    const T & m_value;

    InitDataValue(const T & v, const std::string & name, const std::string & help, DataContainer * o)
    : BaseInitData(name,help,o)
    , m_value(v)
    {}
};

template<class T>
class InitData : public BaseInitData {
public:
    T m_value;

    InitData(const std::string & name, const std::string & help, DataContainer * o)
    : BaseInitData(name,help,o)
    {}
};

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class DataContainer {
    friend class BaseData;
private:
    std::vector<std::shared_ptr<BaseData>> m_setData;//must be declared first because it is used in the constructor of data

public:
    virtual ~DataContainer() {}

    template<class T>
    inline InitDataValue<T> initData(Data<T> * , const T & v, const char * name, const char * help) {
        return InitDataValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitData<T> initData(Data<T> * , const char * name, const char * help) {
        return InitData<T>(name,help,this);
    }

    inline const std::vector<std::shared_ptr<BaseData> > & getData() const {
        return m_setData;
    }

    inline void registerData(BaseData * p) {
        for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
            if ((*it).get() == p) return;
        }

        m_setData.push_back(std::shared_ptr<BaseData>(p,ReleaseDataDestroy));
    }

    inline void unregisterData(BaseData * p) {
        for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
            if ((*it).get() == p) {
                m_setData.erase(it);
                return;
            }
        }
    }

    std::weak_ptr<BaseData> getData(const std::string & name);

    void setAttribute(const std::string & name, const std::string & value);

private:
    static void ReleaseDataDestroy(BaseData* ) {
        //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the param is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    //    p->m_owner = NULL;
    }

};

class BaseData : public virtual Base, public virtual InternalDataOwner {
    friend class DataContainer;

public:
    typedef std::shared_ptr<BaseData> SPtr;
    typedef std::weak_ptr<BaseData> WPtr;

    virtual const std::string & getName() const = 0;

    virtual const std::string & getHelp() const = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getDefaultValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() const = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNbModification() const = 0;

    virtual void endEdit() = 0;

    virtual void copyVoidValueFromData(BaseData * data) = 0;

    virtual void copyVoidValueToData(BaseData * data) const = 0;

    virtual void save(core::helper::TreeElement::SPtr component) const {
        if (getNbModification() == 0) return;
        std::string value = getValueString();
        if (value == getDefaultValueString()) return;

        component->setAttribute(getName(), value);
    }

};



template<bool>
class CopyData;

template<>
class CopyData<true> {
public:
    template<class T1>
    static inline void doCopy(T1 & dst, const T1 & src) { dst = src; }

};

template<>
class CopyData<false> {
public:
    template<class T1>
    static inline void doCopy(T1 & , const T1 & ) {
        std::cerr << "Error copy operator is not defined for " << helper::NameDecoder::decodeFullClassName(typeid(T1)) << std::endl;
    }

};

}
