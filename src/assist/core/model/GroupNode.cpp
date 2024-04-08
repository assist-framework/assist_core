//#include <assist/core/model/GroupNode.h>
//#include <assist/core/Context.h>

//namespace assist::core {

////void TaskNode::load_object(core::helper::TreeElement::SPtr node) {
////    for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
////        if (it->first == "classname") continue;
////        else if (it->first == "template") continue;
////        else if (it->first == "id") continue;
////        else setAttribute(it->first,it->second);
////    }
////}

////void TaskNode::save_object(core::helper::TreeElement::SPtr node) {
////    helper::TreeElement::SPtr component = helper::TreeElement::create(getClassName());

////    if (! getTemplateName().empty()) {
////        component->setAttribute("template", getTemplateName());
////    }

////    if (! getNamespaceName().empty()) {
////        component->setAttribute("namespace", getNamespaceName());
////    }

////    component->setAttribute("id",getId());

////    for (auto itd=getParams().cbegin();itd!=getParams().cend();itd++) {
////        (*itd)->save(component);
//////        component->setAttribute(d->getName(), d->getValueString());
////    }

////    node->insertEndChild(component);
////}

////bool TaskNode::load_connection(core::helper::TreeElement::SPtr connection) {

////    if (! connection->Attribute("src_pin")) {
//////        std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
////        return false;
////    }

////    std::string _src_type;
////    if (connection->Attribute("src_type"))
////        _src_type = connection->Attribute("src_type");

////    if (_src_type == std::string("in")) {
////        if (auto d = getInputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else if (_src_type == std::string("out")) {
////        if (auto d = getOutputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else if (_src_type == std::string("inout")) {
////        if (auto d = getInOutputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else if (_src_type == std::string("signal")) {
////        if (auto d = getInputSignal(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else if (_src_type == std::string("signalout")) {
////        if (auto d = getOutputSignal(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else if (_src_type == std::string("list")) {
////        if (auto d = getDataListInput(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    } else { // test all types
////        if (auto d = getInputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        } else if (auto d = getOutputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        } else if (auto d = getInOutputLink(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        } else if (auto d = getInputSignal(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        } else if (auto d = getDataListInput(connection->Attribute("src_pin")).lock()) {
////            return d->load_connection(connection);
////        }
////    }

////    return false;
//////    std::cerr << "Connection Src cannot find pin " << connection->Attribute("src_pin") << " in task " << getName() << std::endl;
////}

////void TaskNode::save_connection(core::helper::TreeElement::SPtr root) {
////    //Do input links
////    for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
////        auto d = (*itd);
////        d->save_connection(root);
////    }

////    //Do output links
////    for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
////        auto d = (*itd);
////        d->save_connection(root);
////    }

////    //Do output links
////    for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
////        auto d = (*itd);
////        d->save_connection(root);
////    }

////    //Do signalIn links
////    for (auto itd=getInputSignals().cbegin();itd!=getInputSignals().cend();itd++) {
////        auto d = (*itd);
////        d->save_connection(root);
////    }

////    //Do signalOut links
////    for (auto itd=getOutputSignals().cbegin();itd!=getOutputSignals().cend();itd++) {
//////        auto d = (*itd);
////        (*itd)->save_connection(root);
////    }

////    //Do datalist links
////    for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
////        auto d = (*itd);
////        d->save_connection(root);
////    }
////}

//int GroupNodeClass = RegisterObject("GroupNode")
//.add_group<GroupNode>();


//}
