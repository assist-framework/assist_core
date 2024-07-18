#include <assist/core/model/GroupNode.h>
#include <assist/core/Context.h>

namespace assist::core {

void GroupNode::load_object(core::helper::TreeElement::SPtr rootElement) {
    for (auto it=rootElement->attributes().cbegin();it!=rootElement->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "id") continue;
        else setAttribute(it->first,it->second);
    }

    //First pass (creation of every node)
    for (unsigned i=0;i<rootElement->childs().size();i++) {
        helper::TreeElement::SPtr e = rootElement->childs()[i];
        core::Context::getRootContext()->load_treeElement(e,this->getId());
    }
}

BaseConnectable * GroupNode::getConnectable(const std::string & name, const std::string & type) {
    if (type == "param") {
        if (auto l = getParam(name).lock()) return l.get();
    }

    return NULL;
}

void GroupNode::save_object(core::helper::TreeElement::SPtr node) {
    auto group = core::helper::TreeElement::create(getClassName());

    group->setAttribute("id",getId());

    for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
        (*itd)->save(group);
//        component->setAttribute(d->getName(), d->getValueString());
    }

    for (auto it=core::Context::getRootContext()->getNodes().cbegin();it!=core::Context::getRootContext()->getNodes().cend();it++) {
        if ((*it)->getGroupId() != getId()) continue;
        (*it)->save_object(group);
    }

    node->insertEndChild(group);
}

int GroupNodeClass = core::RegisterObject("GroupNode")
.add_group<GroupNode>();

}
