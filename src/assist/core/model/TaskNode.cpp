#include <assist/core/model/TaskNode.h>
#include <assist/core/Context.h>

namespace assist::core {

void TaskNode::load_object(core::helper::TreeElement::SPtr node, std::vector<ConnectionLoading::SPtr> & loading_connections) {
    for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "id") continue;
        else setAttribute(it->first,it->second);
    }

    for (unsigned i=0;i<node->childs().size();i++) {
        helper::TreeElement::SPtr e = node->childs()[i];

        if (e->Value() == "Connection") {
            loading_connections.push_back(ConnectionLoading::create(getId(), e));
        }
    }
}

void TaskNode::save_object(core::helper::TreeElement::SPtr node) {
    helper::TreeElement::SPtr component = helper::TreeElement::create(getClassName());

    if (! getTemplateName().empty()) {
        component->setAttribute("template", getTemplateName());
    }

    if (! getNamespaceName().empty()) {
        component->setAttribute("namespace", getNamespaceName());
    }

    component->setAttribute("id",getId());

    for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
        (*itd)->save(component);
//        component->setAttribute(d->getName(), d->getValueString());
    }

    //Do input links
    for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do output links
    for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do output links
    for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do signalIn links
    for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do signalOut links
    for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    //Do datalist links
    for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
        auto d = (*itd);
        d->save_connection(component);
    }

    node->insertEndChild(component);
}

BaseConnectable * TaskNode::getConnectable(const std::string & name, const std::string & type) {
    if (type == "in") {
        if (auto l = getInputLink(name).lock()) return l.get();
    } else if (type == "out") {
        if (auto l = getOutputLink(name).lock()) return l.get();
        if (auto l = getParam(name).lock()) return l.get();
    } else if (type == "inout") {
        if (auto l = getInOutputLink(name).lock()) return l.get();
    } else if (type == "signal") {
        if (auto l = getInputSignal(name).lock()) return l.get();
    } else if (type == "signalout") {
        if (auto l = getOutputSignal(name).lock()) return l.get();
    } else if (type == "list") {
        if (auto l = getDataListInput(name).lock()) return l.get();
    } else {
        if (auto l = getInputLink(name).lock()) return l.get();
        if (auto l = getOutputLink(name).lock()) return l.get();
        if (auto l = getParam(name).lock()) return l.get();
        if (auto l = getInOutputLink(name).lock()) return l.get();
        if (auto l = getInputSignal(name).lock()) return l.get();
        if (auto l = getOutputSignal(name).lock()) return l.get();
        if (auto l = getDataListInput(name).lock()) return l.get();
    }

    return NULL;
}

}
