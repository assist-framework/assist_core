#pragma once

#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/Allocator.h>
#include <assist/core/model/Base.h>
#include <unordered_set>
#include <unordered_map>

namespace assist::core {

class InternalData;

class CreationCallback {
public:
    typedef std::shared_ptr<CreationCallback> SPtr;

    virtual bool has(const std::string & type) = 0;

    virtual void clear(const std::string & type) = 0;

    virtual bool empty() = 0;

    virtual void componentCreated(void * obj,const std::type_info &) = 0;

};


class CreationCallbackNotifyer {
public:
    virtual void addNotifyer(CreationCallback::SPtr s) {
        //Add the notifyer only if not empty after the inititialization
        if (! s->empty())
            m_notifyer.insert(s);
    }

protected:

    inline bool callback_has(const std::string & type) {
        for (auto it=m_notifyer.cbegin();it!=m_notifyer.cend();it++)
            if ((*it)->has(type))
                return true;

        return false;
    }

    inline void callback_clear(const std::string & type) {
        std::set<CreationCallback::SPtr> toDelete;
        for (auto it=m_notifyer.begin();it!=m_notifyer.end();it++) {
            (*it)->clear(type);
            if ((*it)->empty()) toDelete.insert(*it);
        }
        cleanup(toDelete);
    }

    inline void callback_created(void * obj,const std::type_info & t) {
        std::set<CreationCallback::SPtr> toDelete;
        for (auto it=m_notifyer.begin();it!=m_notifyer.end();it++) {
            (*it)->componentCreated(obj,t);
            if ((*it)->empty()) toDelete.insert(*it);
        }
        cleanup(toDelete);
    }

    void cleanup(std::set<CreationCallback::SPtr> & toDelete) {
        for (auto it=toDelete.cbegin();it!=toDelete.cend();it++) {
            m_notifyer.erase(*it);
        }
    }

private:
    std::unordered_set<CreationCallback::SPtr> m_notifyer;
};

class InternalData : public virtual ParamsContainer, public virtual core::Base {
    friend class InternalDataContainer;

public:
    typedef std::shared_ptr<InternalData> SPtr;

    virtual ~InternalData(){}

    virtual std::string getClassName() const { return helper::NameDecoder::decodeClassName(typeid(*this)); }

    virtual const std::type_info & getTypeInfo() const { return typeid(*this); }

};

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
class InternalDataContainer : public CreationCallbackNotifyer {
public:

    InternalDataContainer(InternalDataOwner * o);

    virtual ~InternalDataContainer();

    template<class KEY>
    inline bool has() {
        size_t hash = typeid(KEY).hash_code();
        if (m_internalData.find(hash)!=m_internalData.cend()) return true;

        //search loading data that are not yet created
        return callback_has(helper::NameDecoder::decodeClassName(typeid(KEY)));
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

    // inline void del(size_t hash) {
    //     m_internalData.erase(hash);
    // }

    // template<class T>
    // inline void del() {
    //     size_t hash = typeid (T).hash_code();
    //     // del(hash);
    //     m_internalData.erase(hash);
    //     clear_in_notifyer(helper::NameDecoder::decodeClassName(typeid(T)));
    // }

    // inline void set(std::shared_ptr<InternalData> ptr, size_t hash) {
    //     m_internalData[hash] = ptr;
    //     componentCreated(ptr.get(),typeid(*ptr.get()));
    // }

    template<class T>
    inline void set(std::shared_ptr<T> ptr) {
        size_t hash = typeid (T).hash_code();
        m_internalData[hash] = ptr;
        callback_created(ptr.get(),typeid(*ptr.get()));
    }

    template<class T>
    inline void clear() {
        size_t hash = typeid (T).hash_code();
        m_internalData.erase(hash);
        callback_clear(helper::NameDecoder::decodeClassName(typeid(T)));
    }

    inline void clear() {
        m_internalData.clear();
    }

    template<class KEY,class CLASS = KEY, class... ARGS>
    inline std::shared_ptr<CLASS> create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it!=m_internalData.cend()) {
            std::cerr << "Error internal data " << core::helper::NameDecoder::decodeClassName(typeid(KEY)) << " already exists" << std::endl;
        }

        std::shared_ptr<CLASS> ptr = std::shared_ptr<CLASS>(new CLASS(args...));
        m_internalData[hash] = ptr;
        callback_created(ptr.get(),typeid(*ptr.get()));
        return ptr;
    }

    template<class KEY,class CLASS = KEY, class... ARGS>
    inline std::shared_ptr<CLASS> get_or_create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            std::shared_ptr<CLASS> ptr = std::shared_ptr<CLASS>(new CLASS(args...));
            m_internalData[hash] = ptr;
            callback_created(ptr.get(),typeid(*ptr.get()));
            return ptr;
        }
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    unsigned size() const { return m_internalData.size(); }

    std::unordered_map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::unordered_map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

private:
    InternalDataOwner * m_owner;
    std::unordered_map<size_t,InternalData::SPtr > m_internalData;
};

}

