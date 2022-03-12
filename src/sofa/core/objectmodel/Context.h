#pragma once

#include <map>
#include <set>
#include <sofa/type/Mat.h>

namespace sofa {

namespace core {

namespace objectmodel {

class BaseObject;
class BaseData;

class BaseContext {
public :

    virtual void addObject(std::shared_ptr<BaseObject> obj, const sofa::type::Vector4 & rect) = 0;

//    virtual void removeObject(std::shared_ptr<BaseObject> obj) = 0;

    virtual void clearScene() = 0;

    virtual void setView(const type::Mat3x3d & M,const type::Vec4d & R) = 0;

    virtual void createConnection(sofa::core::objectmodel::BaseData * in, sofa::core::objectmodel::BaseData * out) = 0;

    virtual const std::vector<std::shared_ptr<BaseObject> > & getObjects() const = 0;

};

//class Context : public BaseContext {
//    friend class BaseObject;


//private:

//    std::set<std::shared_ptr<BaseObject> > m_objects;
//};

}

}

}
