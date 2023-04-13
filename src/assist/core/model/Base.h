#pragma once

#include <set>
#include <map>
#include <string>
#include <list>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>
#include <tinyxml.h>
#include <assist/core/helper/NameDecoder.h>
#include <assist/core/Utils.h>

namespace assist::core {

//Forward declarations

class InternalDataContainer;
class ParametricObject;

template<class T>
class Params;

class Base {
public:
    virtual const std::type_info& getTypeInfo() const = 0;
};

class BaseLink;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class SignalIn;
class SignalOut;
class BaseDataComposite;

class BaseLinkContainer {
public:

    virtual const std::string & getName() const = 0;

    virtual void notify_link(BaseLink * l = NULL) = 0;

    virtual void registerInputLink(BaseDataLinkIn * l) = 0;

    virtual void registerOutputLink(BaseDataLinkOut * l) = 0;

    virtual void registerInOutputLink(BaseDataLinkInOut * l) = 0;

    virtual void unregisterInputLink(BaseDataLinkIn * l) = 0;

    virtual void unregisterOutputLink(BaseDataLinkOut * l) = 0;

    virtual void unregisterInOutputLink(BaseDataLinkInOut * l) = 0;

    virtual void registerSignalIn(SignalIn * l) = 0;

    virtual void registerSignalOut(SignalOut * l) = 0;

    virtual void registerDataComposite(BaseDataComposite * d) = 0;

//    virtual const std::set<BaseDataLinkIn*> & getInputLinks() const = 0;

//    virtual const std::set<BaseDataLinkOut*> & getOutputLinks() const = 0;

//    virtual const std::set<BaseDataLinkInOut*> & getInOutputLinks() const = 0;

//    virtual const std::set<SignalIn*> & getSignaIn() const = 0;

//    virtual const std::set<SignalOut*> & getSignalOut() const = 0;

};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseDataContainer : public virtual Base {
public:

    class Listener {
    public:
        virtual void notify_data_change() = 0;
        virtual void notify_data_deleted() = 0;
    };

    BaseDataContainer()
    : m_modifications(0) {}

    virtual ~BaseDataContainer() {
        for (auto it=m_listener.cbegin();it!=m_listener.cend();it++)
            (*it)->notify_data_deleted();
    }

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    inline void addListener(Listener * l) { m_listener.insert(l); }

    inline void delListener(Listener * l) { m_listener.erase(l); }

    virtual void endEdit() {
        for (auto it=m_listener.cbegin();it!=m_listener.cend();it++)
            (*it)->notify_data_change();

        notify_change();
        ++m_modifications;
    }

    virtual void notify_change() {}

    virtual long getNumberOfModification() const { return m_modifications; }

    virtual void * getValueVoid() = 0;

    virtual InternalDataContainer & internalData() = 0;

protected:
    std::set<Listener*> m_listener;
    long m_modifications;

};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseDataContainer {
public:
    BaseParameter(const std::string & name, const std::string & help, ParametricObject * o);

    class InitParams {
    public:
        const std::string m_name;
        const std::string m_help;
        ParametricObject * m_owner;

        InitParams(BaseParameter * p, const std::string & name, const std::string & help, ParametricObject * o);
    };

    const std::string & getName() const { return m_name; }

    std::string getHelp() const { return m_help; }

private:
    std::string m_name;
    std::string m_help;
    ParametricObject * m_owner;
};



/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParametricObject {
    friend class ObjectFactory;

public:

    ParametricObject() {}

    virtual ~ParametricObject() {}

    virtual const std::string & getName() const = 0;

    virtual inline void setAttribute(const char * name, const char * value) {
        for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
            auto data = *it;

            if (data->getName() == std::string(name)) {
                data->setValueString(value);
                return;
            }
        }
    }


    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * p, const T v, const char * name, const char * help) {
        return typename Params<T>::InitParams(p,v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * p, const char * name, const char * help) {
        return typename Params<T>::InitParams(p,name,help,this);
    }

    inline void registerParam(BaseParameter * p) { m_setParams.insert(p); }

    inline void unregisterParam(BaseParameter * p) { m_setParams.erase(p); }

    const std::set<BaseParameter *> & getParams() const {
        return m_setParams;
    }

private:
    std::set<BaseParameter *> m_setParams;//must be declared first because it is used in the constructor of data

};


/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
///
class InternalDataContainer {
public:

    class InternalData {
        friend class InternalDataContainer;
    public:
        virtual ~InternalData() {}

        const std::string & getName() const { return m_name; }

    protected:
        mutable std::string m_name;

        void initName() { m_name = helper::NameDecoder::decodeClassName(typeid(*this)); }

        InternalData() {}
    };

    class InternalDataWithParams : public InternalData, public ParametricObject {
    public:
        virtual ~InternalDataWithParams() {}

        const std::string & getName() const override { return InternalDataContainer::InternalData::getName(); }

        virtual void loadFromXml(TiXmlElement * loadedInternalData) {
            for (const TiXmlAttribute *attr = loadedInternalData->FirstAttribute(); attr != 0; attr = attr->Next())
                this->setAttribute(attr->Name(), attr->Value());
        }

        virtual void saveToXml(TiXmlElement&  currXmlElem) {
            TiXmlElement internalDataXml(this->getName());

            for (auto itdp = this->getParams().cbegin(); itdp != this->getParams().cend(); itdp++)
                internalDataXml.SetAttribute((*itdp)->getName(), (*itdp)->getValueString());

            currXmlElem.InsertEndChild(internalDataXml);
        }

    protected:
        InternalDataWithParams() {}
    };

    InternalDataContainer() : m_loadedXMLElements("none") {}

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
        return reinterpret_cast<CLASS*>(it->second.get());
    }

    template<class CLASS>
    inline void initFromXML(CLASS * ptr) {
        if (std::string(m_loadedXMLElements.Value()) == std::string("none")) return;

        //Find if internal data has already been loaded from view file
        InternalDataWithParams * po = dynamic_cast<InternalDataWithParams*>(ptr);
        if(po == NULL) return;

        TiXmlElement *loadedInternalData = m_loadedXMLElements.FirstChildElement(ptr->getName());
        if (loadedInternalData) {
            po->loadFromXml(loadedInternalData);
            m_loadedXMLElements.RemoveChild(loadedInternalData); //Delete XML component: avoids saving it twice afterwards
        }
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() const { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() const { return m_internalData.cend(); }

    inline void setXmlElements(TiXmlElement& elem) { m_loadedXMLElements = elem; }

    inline const TiXmlElement& getXmlElements() const  { return m_loadedXMLElements; }

private:

    TiXmlElement m_loadedXMLElements;
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};



template<class T>
class ReadableT : virtual public BaseDataContainer
{
public:

    ReadableT() = default;

    virtual ~ReadableT() = default;

    virtual inline const T & getValue() const = 0 ;

    virtual std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    virtual void setValueString(const char * /*v*/) override {}

};


template<class T>
class WritableT :  public ReadableT<T> {
public:

    WritableT() = default;

    virtual ~WritableT() = default;

    virtual inline T & beginEdit()  = 0 ;

    virtual inline void setValue(const T & v) = 0;


    virtual void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        BaseDataContainer::endEdit();
    }

//	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

};

class DataInitializer {
public:
    DataInitializer(BaseLinkContainer * owner)
    : m_owner(owner){}

    void registerDataComposite(const BaseDataComposite * c) {
        m_owner->registerDataComposite((BaseDataComposite*) c);
    }

private:
    BaseLinkContainer * m_owner;
};

template<class T>
const T& operator<<(DataInitializer &,const T & v) {
    return v;
}

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
/// This is necessary to get common class for widgets
template<class T>
class BaseTDataContainer : virtual public WritableT<T>, public virtual BaseLinkContainer {
public:

    const inline T & initDataNodeValue(const T & value) {
        DataInitializer i(this);
        return i<<value; // use the << operator to provide the data(value) about which class is the owner
    }

    BaseTDataContainer()
    : m_value( initDataNodeValue(T()) ) {}

    BaseTDataContainer(const T & v)
    : m_value( initDataNodeValue(v)) {}

    virtual ~BaseTDataContainer() = default;

    virtual inline T & beginEdit() override  { return m_value; }

    virtual inline const T & getValue() const override  { return m_value; }

    virtual inline void setValue(const T & v) override  {
        beginEdit() = v;
        BaseDataContainer::endEdit();
    }

    virtual void * getValueVoid() { return (void*) &m_value; }

    void notify_link(BaseLink * /*l*/ = NULL) override {}

    void registerInputLink(BaseDataLinkIn * ) override {
        std::cerr << "No BaseDataLinkIn can be registered to Params " << std::endl;
    }

    void registerOutputLink(BaseDataLinkOut * ) override {
        std::cerr << "No BaseDataLinkOut can be registered to Params " << std::endl;
    }

    void registerInOutputLink(BaseDataLinkInOut * ) override {
        std::cerr << "No BaseDataLinkInOut can be registered to Params " << std::endl;
    }

    void unregisterInputLink(BaseDataLinkIn * ) override {
        std::cerr << "No BaseDataLinkIn can be registered to Params " << std::endl;
    }

    void unregisterOutputLink(BaseDataLinkOut * ) override {
        std::cerr << "No BaseDataLinkOut can be registered to Params " << std::endl;
    }

    void unregisterInOutputLink(BaseDataLinkInOut * ) override {
        std::cerr << "No BaseDataLinkInOut can be registered to Params " << std::endl;
    }

    void registerSignalIn(SignalIn * ) override {
        std::cerr << "No SignalIn can be registered to Params " << std::endl;
    }

    void registerSignalOut(SignalOut * ) override {
        std::cerr << "No SignalOut can be registered to Params " << std::endl;
    }

    void registerDataComposite(BaseDataComposite * ) {
        std::cerr << "No BaseDataComposite can be registered to Params " << std::endl;
    }

protected:
    T m_value;
};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public ParametricObject {
    friend class ObjectFactory;

public:
    BaseNode() = default;

    virtual ~BaseNode() = default;

    virtual void setName(const std::string & name) = 0;

    inline std::string getClassName() const { return m_className; }

    inline std::string getTemplateName() const { return m_templateName; }

    virtual InternalDataContainer & internalData() = 0;

    virtual BaseNode * duplicateToContext(const std::list<std::string>& omit) const final;

    virtual BaseNode * duplicateToContext() const;


private:
    std::string m_className;
    std::string m_templateName;

};

class BaseDataNode : public BaseNode, virtual public BaseDataContainer {
public:
    BaseDataNode() = default;

    virtual ~BaseDataNode() = default;

    virtual InternalDataContainer & internalData() = 0;

    virtual bool saveValue() = 0;

    virtual bool loadValue() = 0;

    virtual const std::string & getName() const = 0;


};

}
