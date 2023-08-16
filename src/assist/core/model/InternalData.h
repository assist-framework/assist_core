#pragma once

#include <assist/core/model/Base.h>

namespace assist::core {


class TreeElement {
public:
    typedef std::shared_ptr<TreeElement> SPtr;
    typedef std::vector<SPtr> ChildElements;

    TreeElement(const std::string & v)
    : m_value(v) {}

    const std::string & Value() const { return m_value; }

    const std::map<std::string,std::string> & attributes() const { return m_attributes; }

    const char * Attribute(const std::string & n) const {
        auto it = m_attributes.find(n);
        if (it != m_attributes.cend()) {
            return it->second.c_str();
        }
        return NULL;
    }

    const ChildElements & childs() const { return m_childs; }

    const SPtr findFirstChild(const std::string & value) const {
        for (auto it=m_childs.cbegin();it!=m_childs.cend();it++) {
            if ((*it)->Value() == value)
                return *it;
        }
        return NULL;
    }

    void removeChild(SPtr c) {
        for (auto it=m_childs.begin();it!=m_childs.end();it++) {
            if ((*it) == c) {
                m_childs.erase(it);
                return;
            }
        }
    }

    inline void addAttribute(const std::string & n,const std::string & v) { m_attributes[n] = v; }

    template<class T>
    inline void setAttribute(const std::string & key,const T & v) {
        std::ostringstream ss;
        ss << v;
        m_attributes[key] = ss.str();
    }

    inline void insertEndChild(SPtr child) { m_childs.push_back(child); }

    static inline TreeElement::SPtr create(const std::string & name) { return TreeElement::SPtr(new TreeElement(name)); }

private:
    std::string m_value;
    std::map<std::string,std::string> m_attributes;
    ChildElements m_childs;
};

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

        virtual void loadFromXml(TreeElement::SPtr loadedInternalData) {
            for (auto it=loadedInternalData->attributes().cbegin(); it!=loadedInternalData->attributes().cend(); it++)
                this->setAttribute(it->first, it->second);
        }

        virtual void saveToXml(TreeElement::SPtr currXmlElem) {
            TreeElement::SPtr internalDataXml = TreeElement::create(this->getName());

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
    inline CLASS * get(size_t hash) {
        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) return NULL;
        return reinterpret_cast<CLASS*>(it->second.get());
    }

    template<class KEY,class CLASS = KEY>
    inline CLASS * get() {
        size_t hash = typeid(KEY).hash_code();
        return get<CLASS>(hash);
    }


    inline void set(InternalData * ptr, size_t hash) {
        ptr->initName();
        initFromXML(ptr);
        m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
    }

    template<class T>
    inline void set(InternalData * ptr) {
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
    inline CLASS * get_or_create(ARGS... args) {
        size_t hash = typeid (KEY).hash_code();

        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) {
            CLASS * ptr = new CLASS(args...);
            ptr->initName();
            initFromXML(ptr);

            m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
            return ptr;
        }
        return dynamic_cast<CLASS*>(it->second.get());
    }

    template<class CLASS>
    inline void initFromXML(CLASS * ptr) {
        if (std::string(m_loadedXMLElements->Value()) == std::string("none")) return;

        //Find if internal data has already been loaded from view file
        InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr);
        if(po == NULL) return;

        TreeElement::SPtr loadedInternalData = m_loadedXMLElements->findFirstChild(ptr->getName());
        if (loadedInternalData) {
            po->loadFromXml(loadedInternalData);
            m_loadedXMLElements->removeChild(loadedInternalData); //Delete XML component: avoids saving it twice afterwards
        }
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    inline void setXmlElements(TreeElement::SPtr elem) { m_loadedXMLElements = elem; }

    inline const TreeElement::SPtr getXmlElements() const  { return m_loadedXMLElements; }

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

private:
    InternalDataOwner * m_owner;
    TreeElement::SPtr m_loadedXMLElements;
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};

}
