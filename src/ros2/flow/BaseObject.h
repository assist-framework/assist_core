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

#include <ros2/flow/model/BaseNode.h>

namespace ros2::flow {

class BaseObject : public BaseNode {
    friend class BaseData;
private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data

public:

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
        }

    private:
        BaseObject * m_object;
    };

    Params<std::string> d_name;
    Params<bool> d_printLog;

    mutable InternalStreamOut sout;
    mutable InternalStreamErr serr;
    mutable InternalStreamEndl sendl;

    BaseObject()
    : d_name(initParams(&d_name, "name", "Name of the component"))
    , d_printLog(initParams(&d_printLog, true, "printLog", "Print the log of the component on terminal"))
    , sout(this)
    , serr(this)
    , sendl(this) {}

    virtual ~BaseObject();

    void setName(const std::string & name) override {
        d_name.setValue(name);
    }

    std::string getName() const override {
        return d_name.getValue();
    }

    virtual void init() {}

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

    void registerData(BaseData * d);

    void unregisterData(BaseData * d);

    InternalDataContainer & internalData() override { return m_internalData; }

protected:
    std::stringstream stream;
    InternalDataContainer m_internalData;

};

}
