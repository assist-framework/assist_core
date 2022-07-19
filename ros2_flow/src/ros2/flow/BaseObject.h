#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>

#include <ros2/flow/type/Vec.h>
#include <ros2/flow/data/Data.h>

namespace ros2::flow {

class BaseObject {
    friend class BaseData;

    template<class U> friend class New;

public:
    class ObjectListener {
    public:

        virtual void notifyDelete() = 0;

        virtual void notifyDataRegistered(flow::BaseData * ) = 0;

        virtual void notifyDataUnRegistered(flow::BaseData * ) = 0;

    };

private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data
    std::set<ObjectListener*> m_listeners;

public:
    typedef std::shared_ptr<BaseObject> SPtr;

    class InternalStreamOut {
    public:
        InternalStreamOut(BaseObject * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (m_object->d_printLog.getValue()) std::cout << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        BaseObject * m_object;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(BaseObject * owner) : m_object(owner), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            m_object->stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

    private:
        BaseObject * m_object;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(BaseObject * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (endl.m_object->d_printLog.getValue()) std::cout << std::endl;
        }

        friend void operator<<(InternalStreamErr & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            std::cerr << std::endl;
        }

        const std::string getLog() const {
            return m_object->stream.str();
        }

        void writeEndline() const {
            m_object->stream << std::endl;
        }

        void clear() const {
            m_object->stream = std::stringstream();
        }

        unsigned size() const {
            return m_object->stream.str().length();
//            m_object->stream.seekg(0, std::ios::end);
//            int size = m_object->stream.tellg();
//            m_object->stream.seekg(0, std::ios::beg);
//            return size;
        }
    private:
        BaseObject * m_object;
    };

//private:
//    Context * m_context;

public:
    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    Data<std::string> d_name;
    Data<bool> d_printLog;



    BaseObject()
//    : m_context(NULL)
    : sout(this)
    , serr(this)
    , sendl(this)
    , d_name(initData(&d_name, "name", "Name of the component"))
    , d_printLog(initData(&d_printLog, true, "printLog", "Print the log of the component on terminal")) {        
        d_name.setOption(flow::DataOption::ADVANCED);
        d_printLog.setOption(flow::DataOption::ADVANCED);
    }

    virtual ~BaseObject();

    virtual void init() {}

    std::string getName() const {
        return d_name.getValue();
    }

    virtual const std::set<BaseData *> & getDataFields() const {
        return m_vecData;
    }

    std::string getPathName() {
        return getName();
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const T v, const char * name, const char * help) {
        return typename Data<T>::InitData(v,name,help,this);
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const char * name, const char * help) {
        return typename Data<T>::InitData(name,help,this);
    }

    virtual void setAttribute(const char * name, const char * value) {
        for (auto it = getDataFields().cbegin(); it != getDataFields().cend(); it++) {
            BaseData * data = *it;

            if (data->getName() == std::string(name)) {
                data->setValue(value);
                return;
            }
        }

        std::cerr << "Error the data " << name << " does not exist in " << getClassName() << std::endl;
    }

    BaseData * findData(const std::string & name) {
        for (auto it = getDataFields().cbegin(); it != getDataFields().cend(); it++) {
            BaseData * data = *it;

            if (data->getName() == name) return data;
        }

        return NULL;
    }

    inline std::string getClassName() const {
        return m_className;
    }

    inline std::string getTemplateName() const {
        return m_templateName;
    }

//    virtual void setContext(Context * c);

//    Context * getContext() { return m_context; }

    void registerData(BaseData * d);

    void unregisterData(BaseData * d);

    void addListener(ObjectListener* l) {
        m_listeners.insert(l);
    }

    void delListener(ObjectListener* l) {
        m_listeners.erase(l);
    }

protected:

    std::stringstream stream;
    std::string m_className;
    std::string m_templateName;


};

}
