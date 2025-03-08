#pragma once

#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/model/Data.h>

namespace assist::core {

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted

class InternalDataContainer {
public:

    class InternalData : public DataContainer {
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

template<class T>
class Params : public BaseParams {
public:
    typedef std::shared_ptr<Params<T> > SPtr;
    typedef std::weak_ptr<Params<T> > WPtr;

    Params(const InitParams<T> & init)
    : m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_owner->registerData(this);
    }

    Params(const InitParamsValue<T> & init)
    : m_owner(init.m_owner)
    , m_name(init.m_name)
    , m_help(init.m_help)
    , m_internalData(this)
    , m_value(init.m_value)
    , m_modifications(0)
    {
        std::ostringstream ss;
        ss << this->getValue();
        m_default_value = ss.str();

        m_owner->registerData(this);
    }

    virtual ~Params() {
        if (m_owner)
            m_owner->unregisterData(this);
    }

    const std::string & getName() const override { return m_name; }

    const std::string & getHelp() const override { return m_help; }

    InternalDataContainer & internalData() override { return m_internalData; }

    virtual const std::type_info & getTypeInfo() const { return typeid(T); }

    T & beginEdit() { return this->m_value; }

    const T & getValue() const { return this->m_value; }

    virtual void endEdit() override {
        this->m_modifications++;

        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

    long getNbModification() const override { return this->m_modifications; }

    const void * getValueVoid() const override { return (const void*) &this->m_value; }

    void * beginEditVoid() override  { return (void*) &this->m_value; }

    void copyVoidValueFromData(BaseParams * l) override {
        const T * src=core::helper::AbiCast::abi_dynamic_cast<T>(l->getValueVoid(),l->getTypeInfo());
        if (src==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(beginEdit(),*src);
        endEdit();
    }

    void copyVoidValueToData(BaseParams * l) const override {
        T * dst=core::helper::AbiCast::abi_dynamic_cast<T>(l->beginEditVoid(),l->getTypeInfo());
        if (dst==NULL) {
            std::cerr << "Cannot cast type " << helper::NameDecoder::decodeFullClassName(getTypeInfo()) << " to " << helper::NameDecoder::decodeFullClassName(l->getTypeInfo()) << std::endl;
            return;
        }

        CopyData<std::is_copy_constructible<T>::value>::doCopy(*dst,getValue());
        l->endEdit();
    }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    virtual std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    virtual void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

    void addCallback(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

    std::string getDefaultValueString() const override { return m_default_value; }

private:
    DataContainer * m_owner;
    std::string m_name;
    const std::string m_help;
    std::vector<std::function<void()> > m_callbacks;
    InternalDataContainer m_internalData;
    T m_value;
    long m_modifications;
    std::string m_default_value;
};

}

namespace assist {

template<class T>
using Params=core::Params<T>;

}
