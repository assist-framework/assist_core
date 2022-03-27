#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>

#include <sofa/type/Vec.h>
#include <sofa/core/objectmodel/Base.h>
#include <sofa/core/objectmodel/Data.h>

namespace sofa {

namespace core {

namespace objectmodel {

class BaseObject : public Base {
    friend class BaseData;

private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data

public:
    typedef std::shared_ptr<BaseObject> SPtr;

    Data<std::string> d_name;
//    Data<bool> f_listening;
//    Data<bool> f_printLog;

    BaseObject()
    : d_name(initData(&d_name, "name", "Name of the component"))
//    , f_listening(initData(&f_listening, false, "listening", "Listening key event"))
//    , f_printLog(initData(&f_printLog, false, "printLog", "Listening key event"))
    {
    }

    virtual ~BaseObject() {}

    virtual void setInitialName() {
        d_name.setValue(m_className+std::to_string((long)this));
    }

    virtual void init() {}

    virtual void bwdInit() {}

    std::string getName() const override {
        return d_name.getValue();
    }

    virtual const std::set<BaseData *> & getDataFields() const {
        return m_vecData;
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const T v, const char * name, const char * help, DataOption op = INOUT) {
        return typename Data<T>::InitData(v,name,op,help,this);
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const char * name, const char * help, DataOption op = INOUT) {
        return typename Data<T>::InitData(name,op,help,this);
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

};

}

}

}
