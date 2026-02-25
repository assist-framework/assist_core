#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

void BaseNode::setOwner(BaseNodeOwner * o) {
    if (m_owner == o) return;

    if (m_owner) {
        auto sptr = m_owner->getNodeSptr(this);
        if (sptr) {
            m_owner->delNode(sptr);
            m_owner = NULL;
            o->addNode(sptr);
        } else {
            o->addNode(std::shared_ptr<BaseNode>(this));
        }
    } else {
        o->addNode(std::shared_ptr<BaseNode>(this));
    }
}

std::weak_ptr<BaseNode> BaseNode::getWptr() {
    if (! m_owner) return std::weak_ptr<BaseNode>();

    for (auto n : m_owner->m_nodes) {
        if (n.get() == this) return n;
    }

    return std::weak_ptr<BaseNode>();
}

std::string BaseNode::getPath() const {
    if (m_owner) return m_owner->getPath() + "." + getName();
    else return getName();
}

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

    if (name.find("/") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '/' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (name.find("@") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '@' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (name.find("~") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '~' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (name.find(".") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '.' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (m_node->m_owner) {
        // if (m_node->m_owner->nameExists(name)) {
        //     std::cerr << "Error cannot change name of " << m_node->getName() << " to id " << name << " since another component has already this name" << std::endl;
        //     //            d_name.setValue(m_name);
        //     return false;
        // }
        m_name = m_node->m_owner->makeUniqueName(name);
    } else {
        m_name = name;
    }

    return true;
}


}
