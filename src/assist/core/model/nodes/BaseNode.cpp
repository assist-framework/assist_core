#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/Context.h>

namespace assist::core {

const char * BaseNode::getDescription() const {
    return ObjectFactory::getObjectDescription(this);
}

bool BaseNode::NodeNameParam::update(const std::string & name) {
    if (name == m_name) return true;

    if (name.empty()) {
        std::cerr << "Cannot set empty name" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (name.find(".") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '.' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (core::Context::getRootContext()->getNode(this->m_node)) { //only for nodes in context !
        if (! core::Context::getRootContext()->isFreeId(name)) {
            std::cerr << "Error cannot change name of " << m_node->getName() << " to id " << name << " since another component has already this name" << std::endl;
            //            d_name.setValue(m_name);
            return false;
        }
    }

    m_name = name;
    return true;
}


}
