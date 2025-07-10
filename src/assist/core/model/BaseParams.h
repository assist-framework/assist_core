#pragma once

#include <assist/core/model/Base.h>
#include <unordered_map>
#include <functional>

namespace assist::core {

class InternalDataOwner;
class ParamsContainer;
class BaseParams;

template<class T>
class Params;

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParamsContainer {
    friend class BaseData;
private:
    std::vector<std::shared_ptr<BaseParams>> m_setData;//must be declared first because it is used in the constructor of data

public:
    virtual ~ParamsContainer() {}

    template<class T>
    inline InitParamsValue<T> initParams(Params<T> * , const T & v, const char * name, const char * help) {
        return InitParamsValue<T>(v,name,help,this);
    }

    template<class T>
    inline InitParams<T> initParams(Params<T> * , const char * name, const char * help) {
        return InitParams<T>(name,help,this);
    }

    inline const std::vector<std::shared_ptr<BaseParams> > & getParams() const {
        return m_setData;
    }

    inline void registerData(BaseParams * p) {
        for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
            if ((*it).get() == p) return;
        }

        m_setData.push_back(std::shared_ptr<BaseParams>(p,ReleaseDataDestroy));
    }

    inline void unregisterData(BaseParams * p) {
        for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
            if ((*it).get() == p) {
                m_setData.erase(it);
                return;
            }
        }
    }

    std::weak_ptr<BaseParams> getParam(const std::string & name);

    std::weak_ptr<BaseParams> getParam(const BaseParams * p);

    void setParam(const std::string & name, const std::string & value);

private:
    static void ReleaseDataDestroy(BaseParams* ) {
        //This function does nothing when the shared pointer is deleted (which may happen when the param is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the param is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
    //    p->m_owner = NULL;
    }

};

class BaseParams : public virtual Base, public virtual InternalDataOwner, public virtual DeleteNotifyer {
    friend class DataContainer;
public:

    BaseParams()
    : m_flag(0) {}

    virtual ~BaseParams() {
        notify_delete_to_listeners();
    }

    typedef enum {
        NO_SAVE = 1<<1,
        SAVE_XML = 1<<2,
    } FlagParams;

    typedef std::shared_ptr<BaseParams> SPtr;
    typedef std::weak_ptr<BaseParams> WPtr;

    virtual const char * getName() const = 0;

    virtual const char * getHelp() const = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getDefaultValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual const void * getValueVoid() const = 0;

    virtual void * beginEditVoid() = 0;

    virtual long getNbModification() const = 0;

    virtual void endEdit() = 0;

    virtual void copyVoidValueFromData(BaseParams * data) = 0;

    virtual void copyVoidValueToData(BaseParams * data) const = 0;

    inline void addFlag(FlagParams f) { m_flag |= f; }

    inline void delFlag(FlagParams f) { m_flag &= ~f; }

    inline bool hasFlag(FlagParams f) const { return m_flag & f; }

    void addCallback(void * key, std::function<void()> f) {
        m_callbacks[key] = f;;
    }

    void delCallback(void * key) {
        m_callbacks.erase(key);
    }

private:
    int m_flag;

protected:
    std::unordered_map<void*,std::function<void()> > m_callbacks;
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
