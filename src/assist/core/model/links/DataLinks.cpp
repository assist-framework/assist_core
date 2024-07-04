#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseDataLinkIn::save_connection(core::helper::TreeElement::SPtr root) {
    if(hasInput()) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

        root->insertEndChild(connection);

        connection->setAttribute("src_id", getOwner()->getId());
        connection->setAttribute("src_pin", getName());
        connection->setAttribute("src_type", getType());

        BaseDataNode* dataNodePtr;
        BaseDataLinkInOut* dataLinkInOutPtr;
        BaseParameter* dataLinkContainerPtr;
        if((dataNodePtr = dynamic_cast<BaseDataNode*>(getLinked()))) { //Optimization to avoid doing all the dynamic casts
            connection->setAttribute("dst_id",dataNodePtr->getId());
            connection->setAttribute("dst_type","data");
        } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(getLinked()))) {//Optimization to avoid doing all the dynamic casts
            connection->setAttribute("dst_id",dataLinkInOutPtr->getOwner()->getId());
            connection->setAttribute("dst_pin",dataLinkInOutPtr->getName());
            connection->setAttribute("dst_type","inout");
        } else if((dataLinkContainerPtr = dynamic_cast<BaseParameter*>(getLinked()))) {//Optimization to avoid doing all the dynamic casts
            if (auto owner = dynamic_cast<BaseNode*>(dataLinkContainerPtr->getOwner())) {
                connection->setAttribute("dst_id",owner->getId());
                connection->setAttribute("dst_pin",dataLinkContainerPtr->getName());
                connection->setAttribute("dst_type","out");
            }
        }
    }
}

void BaseDataLinkOut::save_connection(core::helper::TreeElement::SPtr root) {
    if(hasOutput()) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

    //                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
    //                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
    //                connection->insertEndChild(src);
    //                connection->insertEndChild(dst);
        root->insertEndChild(connection);

        connection->setAttribute("src_id", getOwner()->getId());
        connection->setAttribute("src_pin", getName());
        connection->setAttribute("src_type", getType());

        if(BaseDataNode* dataNodePtr = dynamic_cast<BaseDataNode*>(getLinked())) {
            connection->setAttribute("dst_id",dataNodePtr->getId());
            connection->setAttribute("dst_type","data");
        } else if(BaseParameter* param = dynamic_cast<BaseParameter*>(getLinked())) {
            if (auto owner = dynamic_cast<BaseNode*>(param->getOwner())) {
                connection->setAttribute("dst_id",owner->getId());
                connection->setAttribute("dst_pin",param->getName());
                connection->setAttribute("dst_type","out");
            }
        }
    }
}

void BaseDataLinkInOut::save_connection(core::helper::TreeElement::SPtr root) {
    if(hasInput()) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
        root->insertEndChild(connection);

        connection->setAttribute("src_id", getOwner()->getId());
        connection->setAttribute("src_pin", getName());
        connection->setAttribute("src_type", getType());

        BaseDataNode* dataNodePtr;
        BaseDataLinkInOut* dataLinkInOutPtr;
        BaseParameter* dataLinkContainerPtr;
        if((dataNodePtr = dynamic_cast<BaseDataNode*>(getLinked()))) {//Optimization to avoid doing all the dynamic casts
            connection->setAttribute("dst_id",dataNodePtr->getId());
            connection->setAttribute("dst_type","data");
        } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(getLinked()))) {//Optimization to avoid doing all the dynamic casts
            connection->setAttribute("dst_id",dataLinkInOutPtr->getOwner()->getId());
            connection->setAttribute("dst_pin",dataLinkInOutPtr->getName());
            connection->setAttribute("dst_type","inout");
        } else if((dataLinkContainerPtr = dynamic_cast<BaseParameter*>(getLinked()))) {//Optimization to avoid doing all the dynamic casts
            if (auto owner = dynamic_cast<BaseNode*>(dataLinkContainerPtr->getOwner())) {
                connection->setAttribute("dst_id",owner->getId());
                connection->setAttribute("dst_pin",dataLinkContainerPtr->getName());
                connection->setAttribute("dst_type","out");
            }
        }
    }
    //Output is not save. It's the responsability on the connected input
}

void BaseDataListInput::save_connection(core::helper::TreeElement::SPtr root) {
    for(BaseDataContainer* sig : getLinked()) {
        helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
        root->insertEndChild(connection);

        connection->setAttribute("src_id", getOwner()->getId());
        connection->setAttribute("src_pin", getName());
        connection->setAttribute("src_type", getType());

        if (BaseParameter * dlc = dynamic_cast<BaseParameter*>(sig)) {
            if (auto owner = dynamic_cast<BaseNode*>(dlc->getOwner())) {
                connection->setAttribute("dst_id",owner->getId());
                connection->setAttribute("dst_pin",sig->getName());
                connection->setAttribute("dst_type","out");
            }
        } else if (BaseDataLinkInOut * dlio = dynamic_cast<BaseDataLinkInOut*>(sig)) {
            connection->setAttribute("dst_id",dlio->getOwner()->getId());
            connection->setAttribute("dst_pin",sig->getName());
            connection->setAttribute("dst_type","inout");
        } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
            connection->setAttribute("dst_id",dc->getId());
            connection->setAttribute("dst_type","data");
        }
    }
}

}
