#include <assist/core/model/GroupNode.h>
#include <assist/core/Context.h>

namespace assist::core {

void GroupNode::load_object(core::helper::TreeElement::SPtr rootElement) {
//    //First pass (creation of every node)
//    for (unsigned i=0;i<rootElement->childs().size();i++) {
//        helper::TreeElement::SPtr e = rootElement->childs()[i];

//        if(std::string(e->Value()) == std::string("DataNode")) {
//            load_data(e,g);
//        } else if(std::string(e->Value()) == std::string("Group")) { //If it is a DataNode
//            auto g = createGroup();
//            if (e->Attribute("id")) {
//                size_t id = 0;
//                e->getAttribute("id",id);
//                g->m_id = id;
//            }
//            load_group(e,g->getId());
//        } else { //It is a Task Node
//            load_task(e,g);
//        }
//    }
}

void GroupNode::save_object(core::helper::TreeElement::SPtr node) {

}

bool GroupNode::load_connection(core::helper::TreeElement::SPtr connection) {

}

void GroupNode::save_connection(core::helper::TreeElement::SPtr root) {

}

//int GroupNodeClass = RegisterObject("GroupNode")
//.add_group<GroupNode>();

}
