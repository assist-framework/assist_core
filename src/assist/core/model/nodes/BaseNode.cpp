#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

void BaseNode::setContainerContext(ContainerContext * o) {
    if (m_context == o) return;

    if (m_context) {
        auto sptr = m_context->getNodeSptr(this);
        if (sptr) {
            m_context->delNode(sptr);
            m_context = NULL;
            o->addNode(sptr);
        } else {
            o->addNode(std::shared_ptr<BaseNode>(this));
        }
    } else {
        o->addNode(std::shared_ptr<BaseNode>(this));
    }
}

std::weak_ptr<BaseNode> BaseNode::getWptr() {
    if (! m_context) return std::weak_ptr<BaseNode>();

    for (auto n : m_context->getNodes()) {
        if (n.get() == this) return n;
    }

    return std::weak_ptr<BaseNode>();
}

std::string BaseNode::getConnectablePath(const std::string & c_name) const {
    std::string path = (m_context) ? m_context->getPath(getName()) : getName();
    return path + "." + c_name;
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

    if (m_node->m_context) {
        // if (m_node->m_owner->nameExists(name)) {
        //     std::cerr << "Error cannot change name of " << m_node->getName() << " to id " << name << " since another component has already this name" << std::endl;
        //     //            d_name.setValue(m_name);
        //     return false;
        // }
        m_name = m_node->m_context->makeUniqueName(name);
    } else {
        m_name = name;
    }

    return true;
}


}
