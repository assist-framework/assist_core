#pragma once

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/BaseParams.h>

namespace assist::core {

class InternalData;

class CreationNotifyer {
public:

    CreationNotifyer()
    : m_notifyer(NULL) {}

    class InternalNotifyer {
    public:
        typedef std::shared_ptr<InternalNotifyer> SPtr;

        virtual bool has(const std::string & type) = 0;

        virtual void clear(const std::string & type) = 0;

        virtual void componentCreated(void * obj,const std::type_info &) = 0;
    };

    void setNotifyer(InternalNotifyer::SPtr s) { m_notifyer = s; }

    inline const InternalNotifyer::SPtr getNotifyer() const  { return m_notifyer; }

    inline bool has(const std::string & type) {
        if (m_notifyer) return m_notifyer->has(type);
        return false;
    }

    inline void clear(const std::string & type) {
        if (m_notifyer) return m_notifyer->clear(type);
    }

    inline void componentCreated(void * obj,const std::type_info & t) {
        if (m_notifyer) return m_notifyer->componentCreated(obj,t);
    }

private:
    InternalNotifyer::SPtr m_notifyer;
};


class InternalData : public ParamsContainer {
    friend class InternalDataContainer;

public:
    typedef std::shared_ptr<InternalData> SPtr;

    virtual ~InternalData(){}

    virtual const std::string getClassName() const { return helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual const std::type_info & getTypeInfo() const { return typeid(*this); }
};

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
class InternalDataContainer : public CreationNotifyer {
public:

    InternalDataContainer(InternalDataOwner * o);

    virtual ~InternalDataContainer();

    template<class KEY>
    inline bool has() {
        size_t hash = typeid(KEY).hash_code();
        if (m_internalData.find(hash)!=m_internalData.cend()) return true;

        //search in XML
        if (m_notifyer==NULL) return false;
        return m_notifyer->has(helper::NameDecoder::decodeClassName(typeid(KEY)));
    }


    template<class CLASS>
    inline std::shared_ptr<CLASS> get(size_t hash) {
        auto it = m_internalData.find(hash);
        if (it!=m_internalData.cend()) return std::dynamic_pointer_cast<CLASS>(it->second);
        return NULL;
    }

    template<class KEY,class CLASS = KEY>
    inline std::shared_ptr<CLASS> get() {
        size_t hash = typeid(KEY).hash_code();
        return get<CLASS>(hash);
    }

    inline void del(size_t hash) {
        m_internalData.erase(hash);
    }

    template<class T>
    inline void del() {
        size_t hash = typeid (T).hash_code();
        del(hash);
    }

    inline void set(std::shared_ptr<InternalData> ptr, size_t hash) {
        m_internalData[hash] = ptr;
        componentCreated(ptr.get(),typeid(*ptr.get()));
    }

    template<class T>
    inline void set(std::shared_ptr<InternalData> ptr) {
        size_t hash = typeid (T).hash_code();
        set(ptr,hash);
    }

    template<class T>
    inline void clear() {
        size_t hash = typeid (T).hash_code();
        m_internalData.erase(hash);
        if (m_notifyer) m_notifyer->clear(helper::NameDecoder::decodeClassName(typeid(T)));
    }

    inline void clear() {
        m_internalData.clear();
    }

    template<class KEY,class CLASS = KEY, class... ARGS>
    inline std::shared_ptr<CLASS> get_or_create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            std::shared_ptr<CLASS> ptr = std::shared_ptr<CLASS>(new CLASS(args...));
            m_internalData[hash] = ptr;
            componentCreated(ptr.get(),typeid(*ptr.get()));
            return ptr;
        }
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }


private:
    InternalDataOwner * m_owner;

    std::map<size_t,InternalData::SPtr > m_internalData;

};

}

