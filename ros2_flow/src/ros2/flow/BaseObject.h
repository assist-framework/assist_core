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
#include <ros2/flow/Data.h>
#include <ros2/flow/helper/Messaging.h>

namespace ros2::flow {

class BaseObject {
    friend class BaseData;

private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data

public:
    typedef std::shared_ptr<BaseObject> SPtr;

    class InternalStreamOut {
    public:
        InternalStreamOut(std::stringstream & s) : stream(s), m_empty(true) {}

        template<class T>
        InternalStreamOut & operator<<(const T & str) {
            if (helper::Messaging::loggingRedirected()) std::cout << str;
            stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

        std::stringstream & stream;
        bool m_empty;
    };

    class InternalStreamErr {
    public:
        InternalStreamErr(std::stringstream & s) : stream(s), m_empty(true) {}

        template<class T>
        InternalStreamErr & operator<<(const T & str) {
            std::cerr << str;
            stream << str;
            m_empty = false;
            return *this;
        }

        bool empty() { return m_empty; }

        void reset() { m_empty = true; }

        std::stringstream & stream;
        bool m_empty;
    };

    class InternalStreamEndl {
    public:
        InternalStreamEndl(BaseObject * owner) : m_object(owner) {}

        friend void operator<<(InternalStreamOut & /*os*/, const InternalStreamEndl& endl) {
            endl.writeEndline();
            if (helper::Messaging::loggingRedirected()) std::cout << std::endl;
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

        BaseObject * m_object;
    };

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;
    Data<std::string> d_name;

    BaseObject()
    : sout(stream)
    , serr(stream)
    , sendl(this)
    , d_name(initData(&d_name, "name", "Name of the component"))
    {}

    virtual ~BaseObject() {}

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

    std::string getClassName() const {
        return m_className;
    }

    virtual std::string getTemplateName() const {
        return m_templateName;
    }

    void setClassName(std::string cn,std::string tn) {
        m_className = cn;
        m_templateName = tn;
        d_name.setValue(m_className+std::to_string((long)this));
    }

protected:

    void registerData(BaseData * d) {
        for (auto it = m_vecData.cbegin(); it != m_vecData.cend(); it++) {
            if ((*it)->getName() == d->getName()) {
                std::cerr << "Error the data " << d->getName() << " is already registered " << this->getName()<< std::endl;
                return;
            }
        }
        m_vecData.insert(d);
    }

    void unregisterData(BaseData * d) {
        m_vecData.erase(d);
    }

    std::string m_className;
    std::string m_templateName;
    std::stringstream stream;

};

}
