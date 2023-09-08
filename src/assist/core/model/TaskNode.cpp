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
    const char * _src_type = connection->Attribute("src_type");
    const char * _src_pin = connection->Attribute("src_pin");
    const char * _dst_type = connection->Attribute("dst_type");
    const char * _dst_id = connection->Attribute("dst_id");
    const char * _dst_pin = connection->Attribute("dst_pin");
    core::Context * ctx = Context::getRootContext();

    if (! _src_pin) {
        std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
        return;
    }
    if (! _src_type) {
        std::cerr << "Cannot load Src without type" << std::endl;
        return;
    }
    if (! _dst_id) {
        std::cerr << "Cannot load Dst without id" << std::endl;
        return;
    }
    if (! _dst_type) {
        std::cerr << "Cannot load Dst without type" << std::endl;
        return;
    }

    std::string src_type(_src_type);

    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (src_type=="in") {
        BaseDataLinkIn::SPtr dataLinkIn = getInputLink(_src_pin).lock();
        if (! dataLinkIn) {
            std::cerr << "Connection Src cannot find input pin " << _src_pin << " in task " << getName() << std::endl;
            return;
        }

        if (dst_type == "data") {
            core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

            if (! data) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            if(dataLinkIn->canConnect(data->getTypeInfo())) dataLinkIn->connect(data.get());
            else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to " << data->getName() << std::endl;
        } else if (dst_type == "inout") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find dst task with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find inout pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(dataLinkIn->canConnect(link_dst->getTypeInfo())) dataLinkIn->connect(link_dst.get());
            else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to " << link_dst->getName() << std::endl;
        } else if (dst_type == "out") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find dst task with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkContainer::SPtr link_dst = task_dst->getOutputData(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find out pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(dataLinkIn->canConnect(link_dst->getTypeInfo())) dataLinkIn->connect(link_dst.get());
            else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to " << link_dst->getName() << std::endl;
        } else {
            std::cerr << "Input links can only be linked to data/inout/out destination type" << std::endl;
            return;
        }
    } else if (src_type=="out") {
        BaseDataLinkOut::SPtr dataLinkOut =  getOutputLink(_src_pin).lock();
        if (! dataLinkOut) {
            std::cerr << "Connection Src cannot find out pin " << _src_pin << " in task " << getName() << std::endl;
            return;
        }

        if (dst_type == "data") {
            core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

            if (! data) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            if(dataLinkOut->canConnect(data->getTypeInfo())) dataLinkOut->connect(data.get());
            else std::cerr << "Cannot connect " << dataLinkOut->getName() << " to " << data->getName() << std::endl;
        } else {
            std::cerr << "Output links can only be linked to data destination type" << std::endl;
            return;
        }
    } else if (src_type=="inout") {
        BaseDataLinkInOut::SPtr dataLinkInOut =  getInOutputLink(_src_pin).lock();
        if (! dataLinkInOut) {
            std::cerr << "Connection Src cannot find inout pin " << _src_pin << " in task " << getName() << std::endl;
            return;
        }

        if (dst_type == "data") {
            core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

            if (! data) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            if(dataLinkInOut->canConnect(data->getTypeInfo())) dataLinkInOut->connect(data.get());
            else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to " << data->getName() << std::endl;
        } else if (dst_type == "inout") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(dataLinkInOut->canConnect(link_dst->getTypeInfo())) dataLinkInOut->connect(link_dst.get());
            else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to " << link_dst->getName() << std::endl;
        } else if (dst_type == "out") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkContainer::SPtr link_dst = task_dst->getOutputData(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(dataLinkInOut->canConnect(link_dst->getTypeInfo())) dataLinkInOut->connect(link_dst.get());
            else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to " << link_dst->getName() << std::endl;
        } else {
            std::cerr << "Inout links can only be linked to data/inout/out destination type" << std::endl;
            return;
        }
    } else if (src_type=="signal") {
        Signal::SPtr signal = getSignal(_src_pin).lock();
        if (! signal) {
            std::cerr << "Connection Src cannot find signal pin " << _src_pin << " in task " << getName() << std::endl;
            return;
        }


        if (dst_type == "data") {
            core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

            if (! data) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            if(signal->canConnect(data->getTypeInfo())) signal->connect(data.get());
            else std::cerr << "Cannot connect " << signal->getName() << " to " << data->getName() << std::endl;
        } else if (dst_type == "inout") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkInOut::SPtr link_dst = task_dst->getInOutputLink(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(signal->canConnect(link_dst->getTypeInfo())) signal->connect(link_dst.get());
            else std::cerr << "Cannot connect " << signal->getName() << " to " << link_dst->getName() << std::endl;
        } else if (dst_type == "out") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkContainer::SPtr link_dst = task_dst->getOutputData(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find inoput pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(signal->canConnect(link_dst->getTypeInfo())) signal->connect(link_dst.get());
            else std::cerr << "Cannot connect " << signal->getName() << " to " << link_dst->getName() << std::endl;
        } else {
            std::cerr << "Signal links can only be linked to data/inout/out destination type" << std::endl;
            return;
        }
    } else if (src_type=="list") {
        BaseDataListInput::SPtr list =  getDataListInput(_src_pin).lock();
        if (! list) {
            std::cerr << "Connection Src cannot find list pin " << _src_pin << " in task " << getName() << std::endl;
            return;
        }

        if (dst_type == "data") {
            core::BaseDataNode::SPtr data = ctx->getData(dst_id).lock();

            if (! data) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            if(list->canConnect(data->getTypeInfo())) list->connect(data.get());
            else std::cerr << "Cannot connect " << list->getName() << " to " << data->getName() << std::endl;
        } else if (dst_type == "out") {
            core::TaskNode::SPtr task_dst = ctx->getTask(dst_id).lock();

            if (! task_dst) {
                std::cerr << "Cannot find data with id " << dst_id << std::endl;
                return;
            }

            BaseDataLinkContainer::SPtr link_dst = task_dst->getOutputData(_dst_pin).lock();
            if (! link_dst) {
                std::cerr << "Connection Dst cannot find out pin " << _dst_pin << " in task " << task_dst->getName() << std::endl;
                return;
            }

            if(list->canConnect(link_dst->getTypeInfo())) list->connect(link_dst.get());
            else std::cerr << "Cannot connect " << list->getName() << " to " << link_dst->getName() << std::endl;
        } else {
            std::cerr << "Inout links can only be linked to data/out destination type" << std::endl;
            return;
        }
    }
}

void TaskNode::save_connection(core::helper::TreeElement::SPtr root) {
    auto object= this;

    //Do input links
    for (auto itd=object->getInputLinks().cbegin();itd!=object->getInputLinks().cend();itd++) {
        auto d = (*itd);
        if(d->isConnected()) {
            helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
            root->insertEndChild(connection);

            connection->setAttribute("src_id", object->getId());
            connection->setAttribute("src_pin", d->getName());
            connection->setAttribute("src_type", "in");

            BaseDataNode* dataNodePtr;
            BaseDataLinkInOut* dataLinkInOutPtr;
            BaseDataLinkContainer* dataLinkContainerPtr;
            if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) { //Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataNodePtr->getId());
                connection->setAttribute("dst_type","data");
            } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataLinkInOutPtr->getOwner()->getId());
                connection->setAttribute("dst_pin",dataLinkInOutPtr->getName());
                connection->setAttribute("dst_type","inout");
            } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataLinkContainerPtr->getOwner()->getId());
                connection->setAttribute("dst_pin",dataLinkContainerPtr->getName());
                connection->setAttribute("dst_type","out");
            }
        }
    }

    //Do output links
    for (auto itd=object->getOutputLinks().cbegin();itd!=object->getOutputLinks().cend();itd++) {
        auto d = (*itd);

        if(d->isConnected()) {
            helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
            root->insertEndChild(connection);

            connection->setAttribute("src_id", object->getId());
            connection->setAttribute("src_pin", d->getName());
            connection->setAttribute("src_type", "out");

            if(BaseDataNode* dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked())) {
                connection->setAttribute("dst_id",dataNodePtr->getId());
                connection->setAttribute("dst_type","data");
            }
        }
    }


    //Do output links
    for (auto itd=object->getInOutputLinks().cbegin();itd!=object->getInOutputLinks().cend();itd++) {
        auto d = (*itd);

        if(d->isConnected()) {
            helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
            root->insertEndChild(connection);

            connection->setAttribute("src_id", object->getId());
            connection->setAttribute("src_pin", d->getName());
            connection->setAttribute("src_type", "inout");

            BaseDataNode* dataNodePtr;
            BaseDataLinkInOut* dataLinkInOutPtr;
            BaseDataLinkContainer* dataLinkContainerPtr;
            if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataNodePtr->getId());
                connection->setAttribute("dst_type","data");
            } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataLinkInOutPtr->getOwner()->getId());
                connection->setAttribute("dst_pin",dataLinkInOutPtr->getName());
                connection->setAttribute("dst_type","inout");
            } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                connection->setAttribute("dst_id",dataLinkContainerPtr->getOwner()->getId());
                connection->setAttribute("dst_pin",dataLinkContainerPtr->getName());
                connection->setAttribute("dst_type","out");
            }

        }
    }

    //Do signalIn links
    for (auto itd=object->getSignal().cbegin();itd!=object->getSignal().cend();itd++) {
        auto d = (*itd);

        for(BaseDataContainer* sig : d->getLinked()) {
            helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
            root->insertEndChild(connection);

            connection->setAttribute("src_id", object->getId());
            connection->setAttribute("src_pin", d->getName());
            connection->setAttribute("src_type", "signal");

            if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                connection->setAttribute("dst_id",dlc->getOwner()->getId());
                connection->setAttribute("dst_pin",sig->getName());
                connection->setAttribute("dst_type","out");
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

    //Do datalist links
    for (auto itd=object->getDataListInput().cbegin();itd!=object->getDataListInput().cend();itd++) {
        auto d = (*itd);

        for(BaseDataContainer* sig : d->getLinked()) {
            helper::TreeElement::SPtr connection = helper::TreeElement::create("Connection");

//                helper::TreeElement::SPtr src = helper::TreeElement::create("Src");
//                helper::TreeElement::SPtr dst = helper::TreeElement::create("Dst");
//                connection->insertEndChild(src);
//                connection->insertEndChild(dst);
            root->insertEndChild(connection);

            connection->setAttribute("src_id", object->getId());
            connection->setAttribute("src_pin", d->getName());
            connection->setAttribute("src_type", "list");

            if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                connection->setAttribute("dst_id",dlc->getOwner()->getId());
                connection->setAttribute("dst_pin",sig->getName());
                connection->setAttribute("dst_type","out");
            } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
                connection->setAttribute("dst_id",dc->getId());
                connection->setAttribute("dst_type","data");
            }
        }
    }
}

}
