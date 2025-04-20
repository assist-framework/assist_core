#pragma once

#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/BaseParams.h>

namespace assist::core {

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
class InternalDataContainer {
public:

    class InternalData;

    class InternalDataLoading {
    public:
        typedef std::shared_ptr<InternalDataLoading> SPtr;

        virtual bool has(const std::string & type) = 0;

        virtual void clear(const std::string & type) = 0;

        virtual void internalDataCreated(InternalData * i) = 0;
    };

    class InternalData : public ParamsContainer {
        friend class InternalDataContainer;

    public:
        typedef std::shared_ptr<InternalData> SPtr;

        virtual ~InternalData(){}

        virtual const std::string getClassName() const { return helper::NameDecoder::decodeClassName(typeid(*this)); }

        virtual void loadFromXml(helper::TreeElement::SPtr loadedInternalData);

        virtual void saveToXml(helper::TreeElement::SPtr currXmlElem);

    };

    InternalDataContainer(InternalDataOwner * o);

    virtual ~InternalDataContainer();

    template<class KEY>
    inline bool has() {
        size_t hash = typeid(KEY).hash_code();
        if (m_internalData.find(hash)!=m_internalData.cend()) return true;

        //search in XML
        if (m_loading==NULL) return false;
        return m_loading->has(helper::NameDecoder::decodeClassName(typeid(KEY)));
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
        if (m_loading) m_loading->internalDataCreated(ptr.get());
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
        if (m_loading) m_loading->clear(helper::NameDecoder::decodeClassName(typeid(T)));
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
            if (m_loading) m_loading->internalDataCreated(ptr.get());
            return ptr;
        }
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

    void setInternalDataLoading(InternalDataLoading::SPtr s) { m_loading = s; }

    inline const InternalDataLoading::SPtr getInternalDataLoading() const  { return m_loading; }

private:
    InternalDataOwner * m_owner;
    InternalDataLoading::SPtr m_loading;
    std::map<size_t,InternalData::SPtr > m_internalData;

};

}

