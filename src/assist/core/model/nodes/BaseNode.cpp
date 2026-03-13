#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/Context.h>

namespace assist::core {

bool check_connection_can_move(core::BaseNode * node,ContainerContext * new_ctx) {
    for (auto n : core::Context::getRootContext()->getAllNodes()) {
        if (n == node) continue;
        for (auto c : node->getConnectable()) {
            for(auto c_to : n->getConnectable()) {
                bool connected = c_to->isConnectedTo(c) || c->isConnectedTo(c_to);

                if (connected) {
                    // if (c_to->getConnectableOwner()->getContainerContext())
                    std::cout  << c_to->getConnectableOwner()->getName() << "::" << c_to->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << " ==> " << connected << std::endl;
                    // std::cerr << cn->getConnectableOwner()->getName() << "::" << cn->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << std::endl;
                    return false;
                }/* else {
                    std::cerr << cn->getConnectableOwner()->getName() << "::" << cn->getName() << " is connected to " << c->getConnectableOwner()->getName() << "::" << c->getName() << " ==> " << connected << std::endl;
                }*/
            }
        }
    }
    return true;
}

void BaseNodeContext::addNode(std::shared_ptr<BaseNode> n) {
    if (n==NULL) {
        std::cerr << "Cannot add a NULL node" << std::endl;
        return;
    }

//        if (n->getName().empty()) generateName(n);
//        if (! isFreeId(n->getName())) generateName(n);
//        if (n->getName().find(".") != std::string::npos) generateName(n);

    if (n->m_context) {
        if (n->m_context != this) {
            auto sptr = n->m_context->getNodeSptr(n.get());
            n->m_context->delNode(sptr);
        }
    }

    n->m_context = this;

    n->d_name.beginEdit().update(makeUniqueName(n->getClassName()));
    n->d_name.endEdit();

    m_nodes.push_back(n);
}

void BaseNodeContext::delNode(std::shared_ptr<BaseNode> node) {
    m_nodes.erase(std::remove(m_nodes.begin(), m_nodes.end(), node), m_nodes.end());
    for (auto c : node->getConnectable()) {
        delInputProxy(c);
        delOutputProxy(c);
    }
}

void BaseNodeContext::delProxy(InputProxy * it) {
    delInputProxy(it->getConnectable());
}

void BaseNodeContext::delProxy(OutputProxy * out) {
    delOutputProxy(out->getConnectable());
}

InputProxy * BaseNodeContext::isExportedAsInput(BaseConnectable * c) {
    for(auto in : m_proxy_input) {
        if(in->getConnectable() == c) return in.get();
    }
    return nullptr;
}

OutputProxy * BaseNodeContext::isExportedAsOutput(BaseConnectable * c) {
    for(auto out : m_proxy_output) {
        if(out->getConnectable() == c) return out.get();
    }
    return nullptr;
}

void BaseNode::setContainerContext(ContainerContext * o) {
    if (m_context == o) return;

    if (m_context) {
        auto sptr = m_context->getNodeSptr(this);

        if (sptr) {
            if (! check_connection_can_move(this,o)) return;
            m_context->delNode(sptr);
            m_context = NULL;
            if (o) o->addNode(sptr);
        } else {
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

    if (name.find("#") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '#' character" << std::endl;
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
