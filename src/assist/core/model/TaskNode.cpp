#include <assist/core/model/TaskNode.h>
#include <assist/core/Context.h>

namespace assist::core {

void TaskNode::load_object(core::helper::TreeElement::SPtr node) {
    for (auto it=node->attributes().cbegin();it!=node->attributes().cend();it++) {
        if (it->first == "classname") continue;
        else if (it->first == "template") continue;
        else if (it->first == "id") {
            size_t id;
            std::stringstream ss(it->second);
            ss>>id;
            setId(id);
        } else setAttribute(it->first,it->second);
    }

    //This loop is here for comptability
    //It will soon be removed
    for (unsigned i=0;i<node->childs().size();i++) {
        core::helper::TreeElement::SPtr c = node->childs()[i];

        if (c->Value() == "Connection") {
            std::cerr << "WARNING YOU ARE YING AN OLD .flow FILE ==> RESAVE YORU FILE" << std::endl;

            core::helper::TreeElement::SPtr connection = core::helper::TreeElement::create("Connection");

            connection->setAttribute("src_id",this->getId());
            if (c->Attribute("task_id")) connection->setAttribute("dst_id",c->Attribute("task_id"));
            if (c->Attribute("data_id")) {
                connection->setAttribute("dst_id",c->Attribute("data_id"));
                connection->setAttribute("dst_type","data");
            }

            if (c->Attribute("in")) {
                connection->setAttribute("src_type","in");
                connection->setAttribute("src_pin",c->Attribute("in"));
            }
            if (c->Attribute("inout")) {
                connection->setAttribute("src_type","inout");
                connection->setAttribute("src_pin",c->Attribute("inout"));
            }
            if (c->Attribute("out")) {
                connection->setAttribute("src_type","out");
                connection->setAttribute("src_pin",c->Attribute("out"));
            }
            if (c->Attribute("signal")) {
                connection->setAttribute("src_type","signal");
                connection->setAttribute("src_pin",c->Attribute("signal"));
            }
            if (c->Attribute("ListInput")) {
                connection->setAttribute("src_type","list");
                connection->setAttribute("src_pin",c->Attribute("ListInput"));
            }


            if (c->Attribute("link_inout")) {
                connection->setAttribute("dst_type","inout");
                connection->setAttribute("dst_pin",c->Attribute("link_inout"));
            }
            if (c->Attribute("link_out")) {
                connection->setAttribute("dst_type","out");
                connection->setAttribute("dst_pin",c->Attribute("link_out"));
            }


            node->getRoot()->insertEndChild(connection);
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
        auto d = (*itd);
        component->setAttribute(d->getName(), d->getValueString());
    }

    node->insertEndChild(component);
}

void TaskNode::load_connection(core::helper::TreeElement::SPtr connection) {

    if (! connection->Attribute("src_pin")) {
        std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
        return;
    }

    std::string _src_type;
    if (connection->Attribute("src_type"))
        _src_type = connection->Attribute("src_type");

    if (_src_type == std::string("in")) {
        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    } else if (_src_type == std::string("out")) {
        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    } else if (_src_type == std::string("inout")) {
        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    } else if (_src_type == std::string("signal")) {
        for (auto itd=getSignal().cbegin();itd!=getSignal().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    } else if (_src_type == std::string("list")) {
        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    } else { // test all types
        for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
        for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
        for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
        for (auto itd=getSignal().cbegin();itd!=getSignal().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
        for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
            auto d = (*itd);
            if (d->getName() == std::string(connection->Attribute("src_pin"))) {
                d->load_connection(connection);
                return;
            }
        }
    }

    std::cerr << "Connection Src cannot find pin " << connection->Attribute("src_pin") << " in task " << getName() << std::endl;
}

void TaskNode::save_connection(core::helper::TreeElement::SPtr root) {
    //Do input links
    for (auto itd=getInputLinks().cbegin();itd!=getInputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(root);
    }

    //Do output links
    for (auto itd=getOutputLinks().cbegin();itd!=getOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(root);
    }

    //Do output links
    for (auto itd=getInOutputLinks().cbegin();itd!=getInOutputLinks().cend();itd++) {
        auto d = (*itd);
        d->save_connection(root);
    }

    //Do signalIn links
    for (auto itd=getSignal().cbegin();itd!=getSignal().cend();itd++) {
        auto d = (*itd);
        d->save_connection(root);
    }

    //Do datalist links
    for (auto itd=getDataListInput().cbegin();itd!=getDataListInput().cend();itd++) {
        auto d = (*itd);
        d->save_connection(root);
    }
}

}
