#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

bool check_connections(core::BaseNode * node) {
    for (auto n : core::Context::getRootContext()->getAllNodes()) {
        if (n == node) continue;
        for (auto c : node->getConnectable()) {
            for(BaseConnectable * cn : n->getConnectable()) {
                bool connected = cn->isConnectedTo(c) || c->isConnectedTo(cn);

                if (connected) {
                    std::cout  << cn->getConnectableOwner()->getName() << "::" << cn->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << " ==> " << connected << std::endl;
                    // std::cerr << cn->getConnectableOwner()->getName() << "::" << cn->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << std::endl;
                    // return false;
                }/* else {
                    std::cerr << cn->getConnectableOwner()->getName() << "::" << cn->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << " ==> " << connected << std::endl;
                }*/
            }
        }
    }
    return true;
}

void BaseNode::setContainerContext(ContainerContext * o) {
    if (m_context == o) return;

    if (m_context) {
        auto sptr = m_context->getNodeSptr(this);
        std::cout << "Has context : " << std::endl;

        if (sptr) {
            check_connections(this);
            m_context->delNode(sptr);
            m_context = NULL;
            o->addNode(sptr);
        } else {
            std::cout << "Add node without context : " << std::endl;
            o->addNode(std::shared_ptr<BaseNode>(this));
        }
    } else {
        o->addNode(std::shared_ptr<BaseNode>(this));
    }
}

std::weak_ptr<BaseNode> BaseNode::getWptr() {
    if (! m_context) return std::weak_ptr<BaseNode>();
    return m_context->getNodeSptr(this);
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
