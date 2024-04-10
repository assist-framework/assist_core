#include <assist/core/model/GroupNode.h>
#include <assist/core/Context.h>

namespace assist::core {

void GroupNode::load_object(core::helper::TreeElement::SPtr rootElement, std::vector<ConnectionLoading::SPtr> & loading_connections) {
    //First pass (creation of every node)
    for (unsigned i=0;i<rootElement->childs().size();i++) {
        helper::TreeElement::SPtr e = rootElement->childs()[i];
        core::Context::getRootContext()->load_treeElement(e,this->getId(),loading_connections);
    }
}

void GroupNode::save_object(core::helper::TreeElement::SPtr node) {
    auto group = core::helper::TreeElement::create("Group");

    group->setAttribute("id",getId());

    for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
        (*itd)->save(group);
//        component->setAttribute(d->getName(), d->getValueString());
    }

    for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
        if (it->second->getGroupId() != getId()) continue;
        it->second->save_object(group);
    }

    node->insertEndChild(group);
}

int GroupNodeClass = core::RegisterObject("GroupNode")
.add_group<GroupNode>();

}
