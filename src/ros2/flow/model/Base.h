#pragma once

#include <set>
#include <map>
#include <string>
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
#include <ros2/flow/helper/NameDecoder.h>
#include <ros2/flow/Utils.h>




namespace ros2::flow {

class Base
{
public:
	Base() = default;
	virtual ~Base() = default;

	virtual const std::type_info& getTypeInfo() const = 0;
};

/// Small class allowing to store internal data (Node,Params,DataNode inherit from that)
/// InternalData may be created by any other process (gui,visual,...) and stored in the object
/// Then can be accessed by providing a class template getInternalData<T> and data associated to class T will be returned (warning it may be null)
/// The data are stored as smart pointer so that when the object is deleted data are also automatically deleted
///

class ParametricObject;


class InternalDataContainer {
public:
    class InternalData {
    public:
        virtual ~InternalData() {}

		inline std::string getName() const {
			return helper::NameDecoder::decodeClassName(typeid(*this));
		}


    };

	InternalDataContainer() : m_loadedXMLElements("none") {}


    template<class KEY,class CLASS = KEY>
    inline CLASS * get() {
        size_t hash = typeid(KEY).hash_code();
        auto it = m_internalData.find(hash);
        if (it==m_internalData.cend()) return NULL;
        return reinterpret_cast<CLASS*>(it->second.get());
    }

    template<class T>
    inline void set(InternalData * ptr) {
        size_t hash = typeid (T).hash_code();

        m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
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

			//Find if internal data has already been loaded from view file
			ParametricObject*  po;
			if( (std::string(m_loadedXMLElements.Value()) != std::string("none")) && (po = dynamic_cast<ParametricObject*>(ptr))) //Little optim : the dynamic cast only happends for object that where presents in the view file
			{
				TiXmlElement *loadedInternalData = m_loadedXMLElements.FirstChildElement(ptr->getName());
				if (loadedInternalData)
				{
					for (const TiXmlAttribute *attr = loadedInternalData->FirstAttribute(); attr != 0; attr = attr->Next())
						po->setAttribute(attr->Name(), attr->Value());
				}
			}
            m_internalData[hash] = std::shared_ptr<InternalData>(ptr);
            return ptr;
        }

        return reinterpret_cast<CLASS*>(it->second.get());
    }

    unsigned size() const { return m_internalData.size(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cbegin() { return m_internalData.cbegin(); }

    std::map<size_t,std::shared_ptr<InternalData> >::const_iterator cend() { return m_internalData.cend(); }

	inline void setXmlElements(TiXmlElement& elem) { m_loadedXMLElements = elem; }

private:

	TiXmlElement m_loadedXMLElements;
    std::map<size_t,std::shared_ptr<InternalData> > m_internalData;
};


/// This is a generic class from which inherits all classes that own data (params, datanode,...)
/// This is essentially to get a common parent type in order to create component from the factory
///
class BaseDataContainer : public virtual Base {
public:

    class Listener {
    public:
        virtual void notify_data_change() = 0;
    };

    virtual std::string getValueString() const = 0;

    virtual void setValueString(const char * str) = 0;

    virtual ~BaseDataContainer(){}

    inline void addListener(Listener * l) { m_listener.insert(l); }

    inline void delListener(Listener * l) { m_listener.erase(l); }

    virtual void endEdit() {
        for (auto it=m_listener.cbegin();it!=m_listener.cend();it++)
            (*it)->notify_data_change();
    }

    virtual InternalDataContainer & internalData() = 0;

protected:
    std::set<Listener*> m_listener;

};

template<class T>
class BaseTConnectable : virtual public BaseDataContainer
{
public:

	BaseTConnectable() = default;

	virtual ~BaseTConnectable() = default;

	virtual inline T & beginEdit()  = 0 ;

	virtual inline const T & getValue() const = 0 ;

	virtual inline void setValue(const T & v) = 0;

	void setValueString(const char * v) override {
		std::string line(v);
		std::stringstream ss(line);
		ss >> beginEdit();
		BaseDataContainer::endEdit();
	}

	std::string getValueString() const override {
		std::ostringstream ss;
		ss << getValue();
		return ss.str();
	}

//	virtual const std::type_info & getTypeInfo() const { return typeid(T); }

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

    std::string getName() const {
        return m_name;
    }

    std::string getHelp() const {
        return m_help;
    }

private:
    std::string m_name;
    std::string m_help;
	ParametricObject * m_owner;
};

/// This is the parent class once we know the contained data
/// Inherited components are Params and DataNode
/// This is necessary to get common class for widgets
template<class T>
class BaseTDataContainer : virtual public BaseTConnectable<T> {
public:

    BaseTDataContainer() : m_value(T()) {}

    BaseTDataContainer(const T & v) : m_value(v) {}


	virtual inline T & beginEdit() override final { return m_value; }

	virtual inline const T & getValue() const override final { return m_value; }

	virtual inline void setValue(const T & v) override final {
        beginEdit() = v;
		BaseDataContainer::endEdit();
    }

protected:
    T m_value;
};

template<class T>
class Params;



/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class ParametricObject {
    friend class BaseData;
    friend class ObjectFactory;

private:
    std::set<BaseParameter *> m_setParams;//must be declared first because it is used in the constructor of data

public:

    virtual ~ParametricObject() {}

	virtual std::string getName() const = 0;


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

    const std::set<BaseParameter *> & getParams() {
        return m_setParams;
    }


};

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public ParametricObject {
    friend class BaseData;
    friend class ObjectFactory;

private:
    std::string m_className;
    std::string m_templateName;

public:

    virtual ~BaseNode() {}

    virtual void setName(const std::string & name) = 0;

    virtual std::string getName() const = 0;


    inline std::string getClassName() const {
        return m_className;
    }

    inline std::string getTemplateName() const {
        return m_templateName;
    }

	virtual InternalDataContainer & internalData() = 0;

};


class InternalDataWithParams : public InternalDataContainer::InternalData, public ParametricObject
{
public:
	virtual ~InternalDataWithParams() = default;
	virtual std::string getName() const { return InternalDataContainer::InternalData::getName(); };

};

//class Connectable {
//public:
//
//    virtual ~Connectable() {}
//
//    virtual InternalDataContainer & internalData() = 0;
//
//    virtual const std::type_info & getTypeInfo() const = 0;
//};

//template<class T>
//class ConnectableT : public  BaseTDataContainer<T> {
//public:
//
//	ConnectableT() : BaseTDataContainer(T()) {}
//
//	ConnectableT(const T & v) : BaseTDataContainer(v) {}
//
//};


class BaseDataNode : public BaseNode, virtual public BaseDataContainer {
public:

    virtual ~BaseDataNode() {}

    virtual InternalDataContainer & internalData() = 0;


};

}
