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

#include <ros2/flow/model/TaskNode.h>

namespace ros2::flow {

class BaseObject : public TaskNode {
    friend class BaseData;
private:
    std::set<BaseData *> m_vecData;//must be declared first because it is used in the constructor of data

public:

    virtual ~BaseObject();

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

    void execute() {}

};

}
