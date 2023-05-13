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
class ParametricContainer;

template<class T>
class Params;

class Base {
public:
    virtual const std::type_info& getTypeInfo() const = 0;
};


class InternalDataOwner : public virtual Base {
public:

    virtual InternalDataContainer & internalData() = 0;

};

class BaseLink;
class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;
class Signal;
class BaseDataLinkContainer;
class BaseDataContainer;

class BaseLinkContainer : public virtual InternalDataOwner {
public:

    typedef enum { DEFAULT, MODIFICATION, CONNECTION, DISCONNECTION } Task_Event;

    virtual const std::string & getName() const = 0;

    virtual void notify_link(Task_Event , BaseLink * l = NULL) = 0;

    virtual void registerInputLink(BaseDataLinkIn * l) = 0;

    virtual void registerOutputLink(BaseDataLinkOut * l) = 0;

    virtual void registerInOutputLink(BaseDataLinkInOut * l) = 0;

    virtual void registerOutputData(BaseDataLinkContainer * l) = 0;

    virtual void registerSignal(Signal * l) = 0;

    virtual void unregisterInputLink(BaseDataLinkIn * l) = 0;

    virtual void unregisterOutputLink(BaseDataLinkOut * l) = 0;

    virtual void unregisterInOutputLink(BaseDataLinkInOut * l) = 0;

    virtual void unregisterOutputData(BaseDataLinkContainer * l) = 0;

    virtual void unregisterSignal(Signal * l) = 0;

    virtual size_t getId() const = 0;
};

class DataListener {
public:
    virtual void notify_data_change(BaseDataContainer * d) = 0;

    virtual void notify_data_deleted(BaseDataContainer * d) = 0;
};

class CanCast {
public:
    typedef std::unique_ptr<CanCast> UPtr;

    virtual bool canCast(const std::type_info &) = 0;

    virtual bool isEq(const std::type_info & p) = 0;

    static UPtr create(const std::type_info & p);
};

/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseDataContainer : public virtual Base, public virtual InternalDataOwner {
protected:
    std::set<DataListener*> m_listener;

public:
    BaseDataContainer() {}

    virtual ~BaseDataContainer() {
        std::set<DataListener*> listener_copy = m_listener;

        for (auto it=listener_copy.cbegin();it!=listener_copy.cend();it++)
            (*it)->notify_data_deleted(this);
    }

    virtual const std::string & getName() const = 0;

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    inline void addListener(DataListener * l) { m_listener.insert(l); }

    inline void delListener(DataListener * l) { m_listener.erase(l); }

    virtual void * getValueVoid() = 0;

    virtual long getNumberOfModification() const = 0;

    virtual void addWriter(BaseDataLinkOut * ) {}

    virtual void delWriter(BaseDataLinkOut * ) {}

    virtual void endEdit() {}

    inline void notify_listeners() {
        for (auto it=this->m_listener.cbegin();it!=this->m_listener.cend();it++)
            (*it)->notify_data_change(this);
    }

};

/// Base class to access internal parameter of a node
/// Each parameter can have internal data so it inhjerits from InternalDataContainer (used for instance to store the widget in the gui)
/// It also inherits from BaseData so that the widget factory can create the associated widget
///
class BaseParameter : virtual public BaseDataContainer {
public:

    class BaseInitParams {
    public:
        const std::string m_name;
        const std::string m_help;
        ParametricContainer * m_owner;

        BaseInitParams(const std::string & name, const std::string & help, ParametricContainer * o)
        : m_name(name)
        , m_help(help)
        , m_owner(o) {}
    };

    BaseParameter(const BaseInitParams & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(NULL) {
        setOwner(init.m_owner);
    }

    void setOwner(ParametricContainer * owner) ;

    const std::string & getName() const { return m_name; }

    std::string getHelp() const { return m_help; }

private:
    std::string m_name;
    std::string m_help;
    ParametricContainer * m_owner;
};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParametricContainer {
public:
    std::set<BaseParameter *> m_setParams;//must be declared first because it is used in the constructor of data

public:

    virtual ~ParametricContainer() {}

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * , const T v, const char * name, const char * help) {
        return typename Params<T>::InitParams(v,name,help,this);
    }

    template<class T>
    inline typename Params<T>::InitParams initParams(Params<T> * , const char * name, const char * help) {
        return typename Params<T>::InitParams(name,help,this);
    }

    inline void registerParam(BaseParameter * p) { m_setParams.insert(p); }

    inline void unregisterParam(BaseParameter * p) { m_setParams.erase(p); }

    const std::set<BaseParameter *> & getParams() const {
        return m_setParams;
    }
};

class ParametricObject : public ParametricContainer {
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

        const std::string & getName() const { return m_name; }

    protected:
        mutable std::string m_name;

        void initName() { m_name = helper::NameDecoder::decodeClassName(typeid(*this)); }

        InternalData(){}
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

    static const std::set<InternalDataContainer*> & getRegisteredInternalData();

    InternalDataOwner * getOwner() { return m_owner; }

private:
    InternalDataOwner * m_owner;
    TiXmlElement m_loadedXMLElements;
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};


class EndDataEdit {
public:
    bool notify_listeners = true;
    bool count_modifications = true;
};

template<class T>
void operator<<(EndDataEdit &,T & ) {}

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
/// This is necessary to get common class for widgets
template<class T>
class BaseTDataContainer : virtual public BaseDataContainer {
public:

    BaseTDataContainer()
    : m_value(T())
    , m_modifications(0) {}

    BaseTDataContainer(const T & v)
    : m_value(v)
    , m_modifications(0) {}

    virtual ~BaseTDataContainer() = default;

    inline T & beginEdit() { return m_value; }

    inline const T & getValue() const { return m_value; }

    inline void setValue(const T & v) {
        beginEdit() = v;
        endEdit();
    }

    void endEdit() {
        EndDataEdit edit;
        edit<<m_value;//notify the value that it has been edited

        if (edit.notify_listeners)
            this->notify_listeners();

        if (edit.count_modifications)
            ++m_modifications;
    }

    long getNumberOfModification() const override { return m_modifications; }

    void * getValueVoid() override { return (void*) &m_value; }

    std::string getValueString() const override {
        std::ostringstream ss;
        ss << getValue();
        return ss.str();
    }

    void setValueString(const char * v) override {
        std::string line(v);
        std::stringstream ss(line);
        ss >> beginEdit();
        endEdit();
    }

protected:
    T m_value;
    long m_modifications;

};


/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public ParametricObject {
    friend class ObjectFactory;

public:
    BaseNode() : m_id(((size_t) this)) {}

    virtual ~BaseNode() = default;

    virtual void setName(const std::string & name) = 0;

    inline std::string getClassName() const { return m_className; }

    inline std::string getTemplateName() const { return m_templateName; }

    virtual InternalDataContainer & internalData() = 0;

    virtual BaseNode * duplicateToContext(const std::list<std::string>& omit) const final;

    virtual BaseNode * duplicateToContext() const;

    inline size_t getId() const { return m_id;}

    inline void setId(size_t s) { m_id = s;}

private:
    std::string m_className;
    std::string m_templateName;
    size_t m_id;
};

class BaseDataNode : public BaseNode, virtual public BaseDataContainer {
public:
    BaseDataNode() = default;

    virtual ~BaseDataNode() = default;

    virtual InternalDataContainer & internalData() = 0;

    virtual bool saveValue() = 0;

    virtual bool hasWriter() const = 0;

    virtual const std::string & getName() const = 0;


};

class DataNodeInitializer {
public:
    DataNodeInitializer(BaseDataNode * owner)
    : m_owner(owner){}

    inline BaseDataNode * getOwner() const { return m_owner; }

private:
    mutable BaseDataNode * m_owner;
};

template<bool T>
class InitParametric;


template<>
class InitParametric<false> {
public:
    template<class T>
    static void inline init(DataNodeInitializer & ,T *) {}
};

template<>
class InitParametric<true> {
public:
    template<class T>
    static void inline init(DataNodeInitializer & init,T * v) {
        if (ParametricContainer * po = dynamic_cast<ParametricContainer*>(v)) {
            std::set<BaseParameter*> params = po->getParams(); // the params will be unregistered. We need to copy since we have to loop on it
            for (auto it=params.cbegin();it!=params.cend();++it)
                (*it)->setOwner(init.getOwner());
        } else {
            std::cerr << "Canno cast the data as a Parametric Container " << std::endl;
        }
    }
};

template<class T>
void operator<<(DataNodeInitializer & init,T & v) {
    InitParametric<std::is_base_of<ParametricContainer,T>::value>::init(init,&v);
}

class CallbackListener : public virtual DataListener {
public:

    CallbackListener() {}

    inline void push_back(std::function<void()> f) {
        m_callbacks.push_back(f);
    }

    void notify_data_change(BaseDataContainer * ) override {
        for (unsigned i=0;i<m_callbacks.size();i++) {
            m_callbacks[i]();
        }
    }

    void notify_data_deleted(BaseDataContainer * ) {}

private:
    std::vector<std::function<void()> > m_callbacks;
};

}
