#include <sofa/core/objectmodel/BaseData.h>
#include <sofa/core/objectmodel/BaseObject.h>
#include <string>
#include <sstream>

namespace sofa {

namespace core {

namespace objectmodel {

BaseData::BaseData(const std::string & name, DataOption op, const std::string & help, BaseObject * o)
: m_name(name)
, m_help(help)
, m_object(o)
, m_option(op) {
    o->registerData(this);
}

BaseData::~BaseData() {
    m_object->unregisterData(this);
}

Base * BaseData::getOwner() const {
    return m_object;
}

}

}

}
