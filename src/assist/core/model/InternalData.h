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

        typedef enum {
    //        EXPORT_IN = 1<<1,
    //        EXPORT_OUT = 1<<2,
            NEED_SAVE = 1<<1,
        } FlagConnectable;

        virtual ~InternalData(){}

        virtual const std::string & getName() const { return m_name; }

        void initName() { m_name = helper::NameDecoder::decodeClassName(typeid(*this)); }

        virtual void loadFromXml(helper::TreeElement::SPtr loadedInternalData);

        virtual void saveToXml(helper::TreeElement::SPtr currXmlElem);

        inline void addFlag(FlagConnectable f) { m_flag |= f; }

        inline void delFlag(FlagConnectable f) { m_flag &= ~f; }

        inline bool hasFlag(FlagConnectable f) { return m_flag & f; }

    protected:
        mutable std::string m_name;
        int m_flag;

        InternalData()
        : m_flag(0){}
    };

    class InternalDataWithParams : public InternalData, public ParametricObject {
    public:

        virtual ~InternalDataWithParams() {}

        virtual const std::string & getName() const override { return InternalDataContainer::InternalData::getName(); }

        virtual void loadFromXml(helper::TreeElement::SPtr loadedInternalData);

        virtual void saveToXml(helper::TreeElement::SPtr currXmlElem);

    protected:

        InternalDataWithParams()
        : InternalData() {
            this->m_flag = NEED_SAVE;
        }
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
        ptr->initName();
        m_internalData[hash] = ptr;

        InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr.get());
        if (po) initFromXML(po);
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
            ptr->initName();
            m_internalData[hash] = ptr;

            InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr.get());
            if (po) initFromXML(po);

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
                    ptr->initName();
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
            InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr);
            if (po) initFromXML(po);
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

    inline void initFromXML(InternalDataWithParams * po) {
        if (m_loadedXMLElements==NULL) return;
        if (std::string(m_loadedXMLElements->Value()) == std::string("none")) return;

        //Find if internal data has already been loaded from view file
        std::vector<core::helper::TreeElement::SPtr> to_remove;
        for (unsigned i=0;i<m_loadedXMLElements->childs().size();i++) {
            if (m_loadedXMLElements->childs()[i]->Value() == po->getName()) {
                po->loadFromXml(m_loadedXMLElements->childs()[i]);
                to_remove.push_back(m_loadedXMLElements->childs()[i]);
            }
        }

        //Delete XML component: avoids saving it twice afterwards
        for (unsigned i=0;i<to_remove.size();i++)
            m_loadedXMLElements->removeChild(to_remove[i]);
    }
};

}
