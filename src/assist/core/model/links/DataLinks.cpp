#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/Context.h>

namespace assist::core {

void BaseDataLinkIn::save_connection(core::helper::TreeElement::SPtr root) {
    if(isConnected()) {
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

bool BaseDataLinkIn::load_connection(core::helper::TreeElement::SPtr connection) {
    const char * _dst_type = connection->Attribute("dst_type");
    const char * _dst_id = connection->Attribute("dst_id");
    const char * _dst_pin = connection->Attribute("dst_pin");
    core::Context * ctx = Context::getRootContext();

    if (! _dst_id) {
//        std::cerr << "Cannot load Dst without id" << std::endl;
        return false;
    }
    if (! _dst_type) {
//        std::cerr << "Cannot load Dst without type" << std::endl;
        return false;
    }
    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (dst_type == "data") {
        core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

        if (! data) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        if(canConnect(data->getTypeInfo())) connect(data.get());
        else std::cerr << "Cannot connect " << getName() << " to " << data->getName() << std::endl;
    } else if (dst_type == "inout") {
        core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find dst task with id " << dst_id << std::endl;
            return false;
        }

        BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find inout pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else if (dst_type == "out") {
        core::BaseNode::SPtr task_dst = ctx->getNode(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find dst task with id " << dst_id << std::endl;
            return false;
        }

        BaseParameter::SPtr link_dst = task_dst->getParam(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find out pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else {
//        std::cerr << "Input links can only be linked to data/inout/out destination type" << std::endl;
        return false;
    }

    return true;
}


void BaseDataLinkOut::save_connection(core::helper::TreeElement::SPtr root) {
    if(isConnected()) {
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

bool BaseDataLinkOut::load_connection(core::helper::TreeElement::SPtr connection) {
    const char * _dst_type = connection->Attribute("dst_type");
    const char * _dst_id = connection->Attribute("dst_id");
    const char * _dst_pin = connection->Attribute("dst_pin");
    core::Context * ctx = Context::getRootContext();

    if (! _dst_id) {
//        std::cerr << "Cannot load Dst without id" << std::endl;
        return false;
    }
    if (! _dst_type) {
//        std::cerr << "Cannot load Dst without type" << std::endl;
        return false;
    }
    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (dst_type == "data") {
        core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

        if (! data) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        if(canConnect(data->getTypeInfo())) connect(data.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << data->getName() << std::endl;
    } else if (dst_type == "out") {
        core::BaseNode::SPtr task_dst = ctx->getNode(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find dst task with id " << dst_id << std::endl;
            return false;
        }

        BaseParameter::SPtr link_dst = task_dst->getParam(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find out pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else {
//        std::cerr << "Output links can only be linked to data destination type" << std::endl;
        return false;
    }

    return true;
}

void BaseDataLinkInOut::save_connection(core::helper::TreeElement::SPtr root) {
    if(isConnected()) {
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
}

bool BaseDataLinkInOut::load_connection(core::helper::TreeElement::SPtr connection) {
    const char * _dst_type = connection->Attribute("dst_type");
    const char * _dst_id = connection->Attribute("dst_id");
    const char * _dst_pin = connection->Attribute("dst_pin");
    core::Context * ctx = Context::getRootContext();

    if (! _dst_id) {
//        std::cerr << "Cannot load Dst without id" << std::endl;
        return false;
    }
    if (! _dst_type) {
//        std::cerr << "Cannot load Dst without type" << std::endl;
        return false;
    }
    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (dst_type == "data") {
        core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

        if (! data) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        if(canConnect(data->getTypeInfo())) connect(data.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << data->getName() << std::endl;
    } else if (dst_type == "inout") {
        core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else if (dst_type == "out") {
        core::BaseNode::SPtr task_dst = ctx->getNode(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        BaseParameter::SPtr link_dst = task_dst->getParam(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else {
//        std::cerr << "Inout links can only be linked to data/inout/out destination type" << std::endl;
        return false;
    }
    return true;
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

bool BaseDataListInput::load_connection(core::helper::TreeElement::SPtr connection) {
    const char * _dst_type = connection->Attribute("dst_type");
    const char * _dst_id = connection->Attribute("dst_id");
    const char * _dst_pin = connection->Attribute("dst_pin");
    core::Context * ctx = Context::getRootContext();

    if (! _dst_id) {
//        std::cerr << "Cannot load Dst without id" << std::endl;
        return false;
    }
    if (! _dst_type) {
//        std::cerr << "Cannot load Dst without type" << std::endl;
        return false;
    }
    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (dst_type == "data") {
        core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

        if (! data) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        if(canConnect(data->getTypeInfo())) connect(data.get());
        else std::cerr << "Cannot connect " << getName() << " to " << data->getName() << std::endl;
    } else if (dst_type == "inout") {
        core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else if (dst_type == "out") {
        core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

        if (! task_dst) {
//            std::cerr << "Cannot find data with id " << dst_id << std::endl;
            return false;
        }

        BaseParameter::SPtr link_dst = task_dst->getParam(_dst_pin).lock();
        if (! link_dst) {
//            std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
            return false;
        }

        if(canConnect(link_dst->getTypeInfo())) connect(link_dst.get());
        else return false;//std::cerr << "Cannot connect " << getName() << " to " << link_dst->getName() << std::endl;
    } else {
//        std::cerr << "Signal/Lists links can only be linked to data/inout/out destination type" << std::endl;
        return false;
    }

    return true;
}


}
