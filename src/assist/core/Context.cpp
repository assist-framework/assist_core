#include <assist/core/Context.h>
#include <assist/core/model/ContextNode.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>
#include <assist/core/helper/XmlLoader.h>
#include <assist/core/helper/FileRepository.h>
#include <assist/core/helper/PluginRepository.h>

namespace assist::core {

assist::core::Context * s_root = NULL;

assist::core::Context * Context::getRootContext() {
    if (s_root == NULL) s_root = new Context();
    return s_root;
}

void Context::delObject(BaseNode * obj) {
    for (auto it=m_data.cbegin();it!=m_data.cend();it++) {
        if ((*it).get() == obj) {
            delData(*it);
            return;
        }
    }

    for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++) {
        if ((*it).get() == obj) {
            delTask(*it);
            return;
        }
    }
}

void Context::delObject(BaseNode::SPtr obj) {
    if (BaseDataNode::SPtr dn = dynamic_pointer_cast<BaseDataNode>(obj)) delData(dn);
    else if (TaskNode::SPtr tn = dynamic_pointer_cast<TaskNode>(obj)) delTask(tn);
}

void Context::clear() {
	m_data.clear();
	m_tasks.clear();
}

BaseNode::WPtr Context::getObject(std::string name)
{
	for (auto it=m_data.cbegin();it!=m_data.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
	for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
    return BaseNode::WPtr();
}

BaseNode::WPtr Context::getObject(size_t id)
{
	for (auto it=m_data.cbegin();it!=m_data.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
	for (auto it=m_tasks.cbegin();it!=m_tasks.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
    return BaseNode::WPtr();
}

//Recursive too
void initTasks(Context * ctx)
{
    for (auto taskIt = ctx->getTasks().begin(); taskIt != ctx->getTasks().end(); ++taskIt)
    {
        (*taskIt)->init();
    }
}

bool Context::loadXML(const std::string & filename,Context * ctx, bool initAsynch )
{
    helper::TreeElement::SPtr rootElement;

    if (! helper::XmlLoader::load_document(rootElement,filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    assist::core::helper::FileRepository::setScenePath(filename);

    ctx->clear();
    ctx->internalData().clear();

    //load plugins
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        // get the name attribute of student
        if (e->Value() != std::string("RequiredPlugin")) continue;
        if (! e->Attribute("plugin")) continue;

        assist::core::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
    }

    //Recursive for every context
    createNodesFromXML(rootElement,ctx);

    //Recursive too
    createLinksFromXML(rootElement,ctx);

    //Last pass to initialize the datas
    initializeDataFromXML(rootElement,ctx);


    if(initAsynch)
    {    //may need to be init asynch to avoid segfault for openGL components coming from sofa
        assist::core::helper::Scheduler::executeLater(
        [ctx]()
        {
            initTasks(ctx);
        });
    }
    else
    {
        initTasks(ctx);
    }
    return true;
}

bool Context::loadView(const std::string & filename,Context * ctx)
{
    helper::TreeElement::SPtr rootElement;

    if (! helper::XmlLoader::load_document(rootElement,filename)) {
        std::cout << "cannot parse view filename = " << filename << std::endl;
        return false;
    }

    //Last pass to initialize the datas
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

        if (std::string(e->Value()) == std::string("Context")) //Context
        {
            ctx->internalData().setXmlElements(e);
        }
        else if (std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
            core::BaseDataNode::SPtr dataNode=NULL;
            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                dataNode = ctx->getData(id).lock();
            } else {
                std::cerr << "Warning loading object without id. It will not be supported soon" << std::endl;
                std::string dataName = std::string( e->Attribute("name"));
                dataNode = ctx->getData(dataName).lock();
            }

            if(dataNode)
                dataNode->internalData().setXmlElements(e);
            else
                std::cout<<"XmlLoader ERROR : could not find data with id "<<e->Attribute("id")<<" while loading the view."<<std::endl;
        }        
        else
        {//Task node

            TaskNode::SPtr task;
            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                task = ctx->getTask(id).lock();
            } else {
                std::cerr << "Warning loading object without id. It will not be supported soon" << std::endl;
                std::string dataName = std::string( e->Attribute("name"));
                task = ctx->getTask(dataName).lock();
            }

            if(task) task->internalData().setXmlElements(e);
            else std::cout<<"XmlLoader ERROR : could not find task with id "<<e->Attribute("id")<<" while loading the view."<<std::endl;

        }

    }

    return true;

}

/// Decode the template name (removing namespaces and class name)
std::string decodeClassName(std::string realname) {
    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return realname;
    else return realname.substr(npos+1,realname.size());
}

/// Decode the template name (removing namespaces and class name)
std::string decodeTemplateName(std::string realname) {
    size_t ntemplate_begin = realname.find_first_of('<');
    size_t ntemplate_end = realname.find_last_of('>');
    if (ntemplate_begin!=std::string::npos && ntemplate_end!=std::string::npos) {
        return realname.substr(ntemplate_begin+1,ntemplate_end-ntemplate_begin-1);
    }

    size_t npos = realname.find_last_of(':');
    if (npos==std::string::npos) return std::string("");
    else return realname.substr(0,npos);
}

std::string decodeNamespaceName(std::string realname) {
    std::cerr << "decodeNamespaceName not implemented" << std::endl;
    size_t ntemplate = realname.find_first_of('<');
    if (ntemplate!=std::string::npos) {
        realname = realname.substr(0,ntemplate);
    }

    return "";
}

//Recursive method
void Context::createNodesFromXML(helper::TreeElement::SPtr rootElement, Context *ctx)
{
    //First pass (creation of every node)
    for (unsigned i=0;i<rootElement->childs().size();i++) {
        helper::TreeElement::SPtr e = rootElement->childs()[i];

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("Connection")) continue;

        if(std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
            assist::core::BaseObjectDescription arg;

            if (e->Attribute("classname")) {
                arg.className = e->Attribute("classname");
                if (e->Attribute("template")) arg.templateName = e->Attribute("template");
                if (e->Attribute("namespace")) arg.namespaceName = e->Attribute("namespace");
            } else {
                std::cerr << "ERROR I didnt' find attribute classname !!! I USE THE TEMPLATE FOR COMPATIBILITY" << std::endl;
                arg.className = decodeClassName(e->Attribute("template"));
                arg.templateName = decodeTemplateName(e->Attribute("template"));
                arg.namespaceName = decodeNamespaceName(e->Attribute("namespace"));
            }

//            for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
//                if (it->first == "classname") continue;
//                if (it->first == "template") continue;
//                if (it->first == "value") continue;
//                if (it->first == "id") continue;

//                arg.setAttribute(it->first,it->second);
//            }

//            core::BaseDataNode* dataNode = core::utils::getObjectFromName(arg.getAttribute("name"),ctx->getDatas()); //Find corresponding data and connect

//            if(!dataNode) //If the data doesn't already exist (might exist if plugin loading add data to the context)
//            {
            core::BaseDataNode::SPtr dataNode = ctx->createData(&arg).lock();
            if (! dataNode)
            {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }

            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                dataNode->setId(id);
            }

            dataNode->load_object(e);
        }
        else //It is a Task Node
        {
            assist::core::BaseObjectDescription arg;
            arg.className = e->Value();
            if (e->Attribute("template")) arg.templateName = e->Attribute("template");
            if (e->Attribute("namespace")) arg.namespaceName = e->Attribute("namespace");

//            for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
//                if (it->first == "template") continue;
//                if (it->first == "value") continue;
//                if (it->first == "id") continue;

//                arg.setAttribute(it->first,it->second);
//            }

            core::TaskNode::SPtr obj = ctx->createTask(&arg).lock();

            if (obj == NULL)
            {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }

            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                obj->setId(id);
            }

            obj->load_object(e);
        }
    }

}

static void load_connection(const char * _src_id,const char * _src_pin,const char * _src_type,
                            const char * _dst_id,const char * _dst_pin,const char * _dst_type,
                            Context *ctx) {


    if (! _src_id) {
        std::cerr << "Cannot load Src without id" << std::endl;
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

    size_t src_id;
    std::string src_type(_src_type);
    std::stringstream ss_src(_src_id);
    ss_src >> src_id;

    size_t dst_id;
    std::string dst_type(_dst_type);
    std::stringstream ss_dst(_dst_id);
    ss_dst >> dst_id;

    if (src_type=="in") {
        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            std::cerr << "Cannot find task with id " << src_id << std::endl;
            return;
        }
        if (! _src_pin) {
            std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
            return;
        }

        BaseDataLinkIn::SPtr dataLinkIn = task->getInputLink(_src_pin).lock();
        if (! dataLinkIn) {
            std::cerr << "Connection Src cannot find input pin " << _src_pin << " in task " << task->getName() << std::endl;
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
        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            std::cerr << "Cannot find task with id " << src_id << std::endl;
            return;
        }
        if (! _src_pin) {
            std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
            return;
        }
        BaseDataLinkOut::SPtr dataLinkOut =  task->getOutputLink(_src_pin).lock();
        if (! dataLinkOut) {
            std::cerr << "Connection Src cannot find out pin " << _src_pin << " in task " << task->getName() << std::endl;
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
        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            std::cerr << "Cannot find task with id " << src_id << std::endl;
            return;
        }
        if (! _src_pin) {
            std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
            return;
        }
        BaseDataLinkInOut::SPtr dataLinkInOut =  task->getInOutputLink(_src_pin).lock();
        if (! dataLinkInOut) {
            std::cerr << "Connection Src cannot find inout pin " << _src_pin << " in task " << task->getName() << std::endl;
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
        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            std::cerr << "Cannot find task with id " << src_id << std::endl;
            return;
        }
        if (! _src_pin) {
            std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
            return;
        }
        Signal::SPtr signal = task->getSignal(_src_pin).lock();
        if (! signal) {
            std::cerr << "Connection Src cannot find signal pin " << _src_pin << " in task " << task->getName() << std::endl;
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
        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            std::cerr << "Cannot find task with id " << src_id << std::endl;
            return;
        }
        if (! _src_pin) {
            std::cerr << "Connection Src with type 'in' needs 'pin' attribute" << std::endl;
            return;
        }
        BaseDataListInput::SPtr list =  task->getDataListInput(_src_pin).lock();
        if (! list) {
            std::cerr << "Connection Src cannot find list pin " << _src_pin << " in task " << task->getName() << std::endl;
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

void Context::createLinksFromXML(helper::TreeElement::SPtr rootElement, Context *ctx) {
    //Second pass (links creation)
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) != std::string("Connection")) continue;

//        helper::TreeElement::SPtr src = NULL;
//        helper::TreeElement::SPtr dst = NULL;

//        for (auto it2=e->childs().cbegin();it2!=e->childs().cend();it2++) {
//            if ((*it2)->Value() == "Src") src = *it2;
//            else if ((*it2)->Value() == "Dst") dst = *it2;
//            else std::cerr << "Cannot load connection with child " << (*it2)->Value() << " =+> ignored " << std::endl;
//        }

//        if (src == NULL) {
//            std::cerr << "Connection need a Src child" << std::endl;
//            continue;
//        }
//        if (dst == NULL) {
//            std::cerr << "Connection need a Dst child" << std::endl;
//            continue;
//        }

        load_connection(e->Attribute("src_id"),e->Attribute("src_pin"),e->Attribute("src_type"),
                        e->Attribute("dst_id"),e->Attribute("dst_pin"),e->Attribute("dst_type"),ctx);

    }
}

static void save_connections(core::helper::TreeElement::SPtr root,const Context *ctx) {

    for(auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        core::TaskNode::SPtr object = *it;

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

void Context::initializeDataFromXML(helper::TreeElement::SPtr rootElement, Context *ctx)
{
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("ContextNode"))
        {
            initializeDataFromXML(e, ctx); //Keep the root context to make global research
        }
        if (std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
            BaseDataNode::SPtr dataNode = NULL;/*ctx->getGlobalTask(id);*/
            if (e->Attribute("id"))
            {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss >> id;
                dataNode = ctx->getData(id).lock();
            }
            else
            {
                dataNode = ctx->getData(std::string(e->Attribute("name"))).lock();
            }
            if (dataNode == NULL) continue;

            if(/*!(dataNode->hasWriter()) && e->Attribute("value") &&*/ e->Attribute("value"))
                dataNode->setValueString(e->Attribute("value"));
        }
    }
}

bool Context::saveXML(const std::string & filename, const Context *ctx) {

    std::cout <<"Saving xml in : "<<filename<<" ..."<<std::endl;

    helper::TreeElement::SPtr node=helper::TreeElement::create("Node");

    //plugins
    std::set<std::string> plugins;
    assist::core::helper::PluginRepository::getLoadedPlugins(plugins);

    for (auto it=plugins.cbegin();it!=plugins.cend();it++)
    {
        helper::TreeElement::SPtr plugin=helper::TreeElement::create("RequiredPlugin");
        plugin->setAttribute("plugin",it->c_str());
        node->insertEndChild(plugin);
    }

    //recursive
    saveContextToXML(node,ctx);

    if (! helper::XmlLoader::save_document(node,filename))
    {
        std::cout << "WARNING : Failed to save xml file ! "<<std::endl;
        return false;
    }


    std::cout << "Xml saving complete ! "<<std::endl;
    assist::core::helper::FileRepository::setScenePath(filename);

    return true;
}


void Context::saveContextToXML(helper::TreeElement::SPtr node, const Context *ctx)
{

    const auto & datas = ctx->getDatas();
    const auto & tasks  = ctx->getTasks();

    node->insertEndChild(helper::NewLineTreeElement::create());
    node->insertEndChild(helper::CommentTreeElement::create("Data"));


    for (auto it=datas.cbegin();it!=datas.cend();it++)
    {
        BaseDataNode::SPtr object = *it;

        helper::TreeElement::SPtr component = helper::TreeElement::create("DataNode");
        component->setAttribute("classname", object->getClassName().c_str());

        if (! object->getTemplateName().empty())
            component->setAttribute("template", object->getTemplateName().c_str());

        if (! object->getNamespaceName().empty())
            component->setAttribute("namespace", object->getNamespaceName().c_str());

        component->setAttribute("id",object->getId());

        object->save_object(component);

        node->insertEndChild(component);
    }

    node->insertEndChild(helper::NewLineTreeElement::create());
    node->insertEndChild(helper::CommentTreeElement::create("Tasks"));

    for (auto it=tasks.cbegin();it!=tasks.cend();it++)
    {
        TaskNode::SPtr object = *it;

        helper::TreeElement::SPtr component = helper::TreeElement::create(object->getClassName());

        if (! object->getTemplateName().empty()) {
            component->setAttribute("template", object->getTemplateName());
        }
        if (! object->getNamespaceName().empty()) {
            component->setAttribute("namespace", object->getNamespaceName());
        }

        component->setAttribute("id",object->getId());

        object->save_object(component);

        node->insertEndChild(component);
    }

    node->insertEndChild(helper::NewLineTreeElement::create());
    node->insertEndChild(helper::CommentTreeElement::create("Connections"));

    save_connections(node,ctx);
}

bool saveNodeInternalData(const InternalDataContainer&  IDC ,helper::TreeElement::SPtr globalXmlElem,helper::TreeElement::SPtr currXmlElem)
{
    bool hasParametricInternalData = false;

    for (auto itd=IDC.cbegin();itd!=IDC.cend();itd++)
    {
        std::shared_ptr<InternalDataContainer::InternalData> d = (*itd).second;

        InternalDataContainer::InternalDataWithParams *intDataWithParams = dynamic_cast<InternalDataContainer::InternalDataWithParams *>(d.get());

        //If internal data is parametric, then it is meaningful to save it;
        if (intDataWithParams)
        {
            intDataWithParams->saveToXml(currXmlElem);
            hasParametricInternalData = true;
        }

    }

    //Save back all the unused XML elements
    for (auto it=IDC.getXmlElements()->childs().cbegin();it!=IDC.getXmlElements()->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;
        hasParametricInternalData  = true;
        currXmlElem->insertEndChild(e);
    }

    //If there have been parametrincInternalData, push the node
    if(hasParametricInternalData)
    {
        globalXmlElem->insertEndChild(currXmlElem);
    }
    return hasParametricInternalData;
}

bool Context::saveView(const std::string & filename, const Context *ctx)
{

    std::cout << "Saving view in : " << filename << " ... " << std::endl;



    helper::TreeElement::SPtr node = helper::TreeElement::create("Node");

    //Save context
    helper::TreeElement::SPtr elem = helper::TreeElement::create("Context");
    saveNodeInternalData(ctx->internalData() ,node,elem);
    saveContextViewToXML(node,ctx);

    if (! helper::XmlLoader::save_document(node,filename))
    {
        std::cout << "WARNING : Failed to save view file ! "<<std::endl;
        return false;
    }

    std::cout << "View saving complete ! "<<std::endl;

    return true;
}

void Context::saveContextViewToXML(helper::TreeElement::SPtr node,const  Context *ctx)
{
    const auto & datas = ctx->getDatas();
    const auto & tasks = ctx->getTasks();

    //First we export datas
    for (auto it=datas.cbegin();it!=datas.cend();it++)
    {
        helper::TreeElement::SPtr _elem = helper::TreeElement::create("DataNode");
        _elem->setAttribute("id", (*it)->getId());

        saveNodeInternalData((*it)->internalData() ,node,_elem);
    }
    //Then we export task
    for (auto it=tasks.cbegin();it!=tasks.cend();it++)
    {
        helper::TreeElement::SPtr _elem = helper::TreeElement::create((*it)->getClassName());
        _elem->setAttribute("id", (*it)->getId());

        saveNodeInternalData((*it)->internalData() ,node,_elem);
    }
}

}
