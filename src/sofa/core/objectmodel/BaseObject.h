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
#include <sofa/core/visual/VisualParams.h>
#include <sofa/core/objectmodel/Context.h>

namespace sofa {

namespace core {

class ObjectFactory;

namespace objectmodel {

template<class T>
class New : public T::SPtr {
    typedef typename T::SPtr SPtr;
public:
    template<class ... Args>
    New(Args&& ... args) : SPtr( new T(std::forward<Args>(args)...) ) {
        this->get()->m_className = T::decodeClassName(typeid(T));
        this->get()->m_templateName = T::decodeTemplateName(typeid(T));
    }
};

class BaseObject : public Base {
    friend class BaseData;
    friend class core::ObjectFactory;

private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data

public:
    typedef std::shared_ptr<BaseObject> SPtr;

    Data<std::string> d_name;
//    Data<bool> f_listening;
//    Data<bool> f_printLog;

    BaseObject()
    : d_name(initData(&d_name, std::string("defaultname"), "name", "Name of the component"))
//    , f_listening(initData(&f_listening, false, "listening", "Listening key event"))
//    , f_printLog(initData(&f_printLog, false, "printLog", "Listening key event"))
    {}

    friend inline bool operator==(const BaseObject::SPtr & lhs, const BaseObject * rhs) {
        return lhs.get() == rhs;
    }

    friend inline bool operator==(const BaseObject * lhs, const BaseObject::SPtr & rhs) {
        return lhs == rhs.get();
    }

    virtual ~BaseObject() {}

    virtual void init() {}

    virtual void bwdInit() {}

    virtual void draw(const core::visual::VisualParams * /*flag*/) {}

    BaseObject * getObject() {
        return this;
    }

    std::string getName() {
        return d_name.getValue();
    }

    template<class T>
    inline friend std::ostream& operator << (std::ostream& out, const T*& /*a*/) {
        return out;
    }

    template<class T>
    inline friend std::istream& operator >> (std::istream& in, T*& /*a*/) {
        return in;
    }

    virtual const std::set<BaseData *> & getDataFields() const {
        return m_vecData;
    }

    std::string getClassName() const {
        return m_className;
    }

    virtual std::string getTemplateName() const {
        return m_templateName;
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const T v, const char * name, const char * help) {
        return typename Data<T>::InitData(v,name,help,this);
    }

    template<class T>
    inline typename Data<T>::InitData initData(Data<T> * /*data*/, const char * name, const char * help) {
        return typename Data<T>::InitData(T(),name,help,this);
    }

    BaseObjectState & getComponentState() {
        return m_componentstate ;
    }

    bool isComponentStateValid() const {
        return m_componentstate.isComponentStateValid();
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

    BaseData * findData(const char *name) {
        for (auto it = getDataFields().cbegin(); it != getDataFields().cend(); it++) {
            BaseData * data = *it;

            if (data->getName() == std::string(name)) return data;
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
