#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/helper/XmlLoader.h>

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
        virtual ~InternalData(){}

        virtual const std::string & getName() const { return m_name; }

        void initName() { m_name = helper::NameDecoder::decodeClassName(typeid(*this)); }

    protected:
        mutable std::string m_name;
        InternalData(){}
    };

    class InternalDataWithParams : public InternalData, public ParametricObject {
    public:
        virtual ~InternalDataWithParams() {}

        virtual const std::string & getName() const override { return InternalDataContainer::InternalData::getName(); }

        virtual void loadFromXml(helper::TreeElement::SPtr loadedInternalData) {
            for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++)
                this->setAttribute(it->first, it->second);
        }

        virtual void saveToXml(helper::TreeElement::SPtr currXmlElem) {
            helper::TreeElement::SPtr internalDataXml = helper::TreeElement::create(this->getName());

            for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
                internalDataXml->setAttribute((*itdp)->getName(), (*itdp)->getValueString());

            currXmlElem->insertEndChild(internalDataXml);
        }

    protected:
        InternalDataWithParams() {}
    };

    InternalDataContainer(InternalDataOwner * o);

    virtual ~InternalDataContainer();

    template<class CLASS>
    inline std::weak_ptr<CLASS> get(size_t hash) {
        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) return std::weak_ptr<CLASS>();
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    template<class KEY,class CLASS = KEY>
    inline std::weak_ptr<CLASS> get() {
        size_t hash = typeid(KEY).hash_code();
        return get<CLASS>(hash);
    }


    inline void set(std::shared_ptr<InternalData> ptr, size_t hash) {
        ptr->initName();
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
    }

    inline void clear() {
        m_internalData.clear();
    }

    template<class KEY,class CLASS = KEY, class... ARGS>
    inline std::weak_ptr<CLASS> get_or_create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            std::shared_ptr<CLASS> ptr = std::shared_ptr<CLASS>(new CLASS(args...));
            ptr->initName();
            m_internalData[hash] = ptr;

            initFromXML(ptr.get());
            return ptr;
        }
        return std::dynamic_pointer_cast<CLASS>(it->second);
    }

    template<class CLASS>
    inline void initFromXML(CLASS * ptr) {
        if (std::string(m_loadedXMLElements->Value()) == std::string("none")) return;

        //Find if internal data has already been loaded from view file
        InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr);
        if(po == NULL) return;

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

//        m_loadedXMLElements->clearChilds(); //Delete XML component: avoids saving it twice afterwards

//        helper::TreeElement::SPtr loadedInternalData = m_loadedXMLElements->findFirstChild(ptr->getName());
//        if (loadedInternalData) {
//            po->loadFromXml(loadedInternalData);
//            m_loadedXMLElements->removeChild(loadedInternalData); //Delete XML component: avoids saving it twice afterwards
//        }
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    inline void setXmlElements(helper::TreeElement::SPtr elem) { m_loadedXMLElements = elem; }

    inline const helper::TreeElement::SPtr getXmlElements() const  { return m_loadedXMLElements; }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

private:
    InternalDataOwner * m_owner;
    helper::TreeElement::SPtr m_loadedXMLElements;
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};

}
