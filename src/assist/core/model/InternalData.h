#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/NameDecoder.h>

namespace assist::core {

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted

class InternalDataContainer {
public:

    class InternalData {
        friend class InternalDataContainer;

    public:
        typedef std::shared_ptr<InternalData> SPtr;

        InternalData()
        : m_loadedXMLElements(NULL) {}

        virtual ~InternalData(){}

        virtual const std::string getClassName() const { return helper::NameDecoder::decodeClassName(typeid(*this)); }

        virtual void loadFromXml(helper::TreeElement::SPtr loadedInternalData);

        virtual void saveToXml(helper::TreeElement::SPtr currXmlElem);

    protected:
        helper::TreeElement::SPtr m_loadedXMLElements;
    };

    class InternalDataWithParams : public InternalData, public ParametricObject {
    public:

        virtual ~InternalDataWithParams() {}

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
        if (m_loadedXMLElements==NULL) return false;
        for (unsigned i=0;i<m_loadedXMLElements->childs().size();i++) {
            if (m_loadedXMLElements->childs()[i]->Value() == helper::NameDecoder::decodeClassName(typeid(KEY))) {
                return true;
            }
        }

        return false;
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
        initFromXML(ptr.get());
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

        clear_from_xml<T>();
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

            initFromXML(ptr.get());

            return ptr;
        }
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    template<class CLASS>
    std::shared_ptr<CLASS> get_from_xml() {
        size_t hash = typeid(CLASS).hash_code();
        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            if (m_loadedXMLElements==NULL) return NULL;

            for (unsigned i=0;i<m_loadedXMLElements->childs().size();i++) {
                if (m_loadedXMLElements->childs()[i]->Value() == helper::NameDecoder::decodeClassName(typeid(CLASS))) {
                    std::shared_ptr<CLASS> ptr = std::shared_ptr<CLASS>(new CLASS());
                    m_internalData[hash] = ptr;
                    initFromXML(ptr.get());
                    return ptr;
                }
            }

            return NULL;
        } else return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    template<class CLASS>
    inline void clear_from_xml() {
        if (m_loadedXMLElements==NULL) return ;

        std::vector<core::helper::TreeElement::SPtr> to_remove;
        for (unsigned i=0;i<m_loadedXMLElements->childs().size();i++) {
            if (m_loadedXMLElements->childs()[i]->Value() == helper::NameDecoder::decodeClassName(typeid(CLASS))) {
                to_remove.push_back(m_loadedXMLElements->childs()[i]);
            }
        }

        //Delete XML component: avoids saving it twice afterwards
        for (unsigned i=0;i<to_remove.size();i++)
            m_loadedXMLElements->removeChild(to_remove[i]);
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    inline void setXmlElements(helper::TreeElement::SPtr elem) {
        m_loadedXMLElements = elem;
        for (auto it=m_internalData.begin();it!=m_internalData.end();it++) {
            auto ptr = it->second.get();
            initFromXML(ptr);
        }
    }

    inline const helper::TreeElement::SPtr getXmlElements() const  { return m_loadedXMLElements; }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

    void loadFromXml(helper::TreeElement::SPtr loadedInternalData);

    void saveToXml(helper::TreeElement::SPtr currXmlElem);


private:
    InternalDataOwner * m_owner;
    helper::TreeElement::SPtr m_loadedXMLElements;
    std::map<size_t,InternalData::SPtr > m_internalData;

    inline void initFromXML(InternalData * po) {
        if (m_loadedXMLElements==NULL) return;

        //Find if internal data has already been loaded from view file
        for (unsigned i=0;i<m_loadedXMLElements->childs().size();i++) {
            if (m_loadedXMLElements->childs()[i]->Value() == po->getClassName()) {
                po->m_loadedXMLElements = m_loadedXMLElements->childs()[i];
                m_loadedXMLElements->removeChild(m_loadedXMLElements->childs()[i]);
                po->loadFromXml(po->m_loadedXMLElements);
                return;
            }
        }
    }
};

}
