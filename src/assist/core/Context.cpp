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

    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it).get() == obj) {
            delContext(*it);
            return;
        }
    }
}

void Context::delObject(BaseNode::SPtr obj) {
    if (BaseDataNode::SPtr dn = dynamic_pointer_cast<BaseDataNode>(obj)) delData(dn);
    else if (TaskNode::SPtr tn = dynamic_pointer_cast<TaskNode>(obj)) delTask(tn);
    else if (ContextNode::SPtr cn = dynamic_pointer_cast<ContextNode>(obj)) delContext(cn);
}

void Context::delContext(ContextNode::WPtr cn) {
    auto c = cn.lock();
    if (!c) return;

    auto it = m_contexts.find(c);
	if (it == m_contexts.cend()) return;
	m_contexts.erase(it);
}

void Context::clear() {
	m_data.clear();
	m_tasks.clear();
    m_contexts.clear();
}

BaseNode::WPtr Context::getLocalObject(std::string name)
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
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++)
	{
		if ((*it)->getName() == name)
		{
			return (*it);
		}
	}
    return BaseNode::WPtr();
}

BaseNode::WPtr Context::getGlobalObject(std::string name)
{
    BaseNode::WPtr local = getLocalObject(name);
    if(local.lock())
    {
        return local;
    }
    for(auto context : m_contexts)
    {
        local = context->getGlobalObject(name);
        if(local.lock())
            return local;
    }
    return BaseNode::WPtr();
}

BaseNode::WPtr Context::getLocalObject(size_t id)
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
	for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++)
	{
		if ((*it)->getId() == id)
		{
			return (*it);
		}
	}
    return BaseNode::WPtr();
}

ContextNode::WPtr Context::getLocalContext(size_t id)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getId() == id) return *it;
    }
    return ContextNode::WPtr();
}

ContextNode::WPtr Context::getLocalContext(std::string name)
{
    for (auto it=m_contexts.cbegin();it!=m_contexts.cend();it++) {
        if ((*it)->getName() == name) return *it;
    }
    return ContextNode::WPtr();
}

TaskNode::WPtr Context::getGlobalTask(size_t id)
{
    TaskNode::WPtr local = getLocalTask(id);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalTask(id);
            if (local.lock())
                return local;
        }
    }
    return TaskNode::WPtr();
}

TaskNode::WPtr Context::getGlobalTask(std::string name)
{
    TaskNode::WPtr local = getLocalTask(name);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalTask(name);
            if (local.lock())
                return local;
        }
    }
    return TaskNode::WPtr();
}

BaseDataNode::WPtr Context::getGlobalData(size_t id)
{
    BaseDataNode::WPtr local =  getLocalData(id);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts)
        {
            local = context->getGlobalData(id);
            if (local.lock())
                return local;
        }
    }
    return BaseDataNode::WPtr();
}


BaseDataNode::WPtr Context::getGlobalData(std::string name)
{
    BaseDataNode::WPtr local = getLocalData(name);
    if (local.lock()) {
        return local;
    } else {
        for(auto context : m_contexts) {
            local = context->getGlobalData(name);
            if (local.lock())
                return local;
        }
    }
    return BaseDataNode::WPtr();
}


BaseNode::WPtr Context::getGlobalObject(size_t id)
{
    BaseNode::WPtr local = getLocalObject(id);
    if(local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalObject(id);

        if(local.lock())
            return local;
    }

    return BaseNode::WPtr();
}

ContextNode::WPtr Context::getGlobalContext(size_t id) {
    ContextNode::WPtr local = getLocalContext(id);
    if(local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalContext(id);

        if(local.lock())
            return local;
    }

    return ContextNode::WPtr();
}


ContextNode::WPtr Context::getGlobalContext(std::string id)
{
    ContextNode::WPtr local = getLocalContext(id);
    if (local.lock()) {
        return local;
    }

    for(auto context : m_contexts) {
        local = context->getGlobalContext(id);

        if(local.lock())
            return local;
    }

    return ContextNode::WPtr();
}


ContextNode::WPtr Context::createContext(BaseObjectDescription* arg)
{
    ContextNode::SPtr obj = ContextNode::SPtr(new ContextNode());
	std::string value;
	for(auto& param : obj->getParams())
	{
		if(( value = arg->getAttribute(param->getName())).size())
			param->setValueString(value.c_str());
	}
    if (obj) m_contexts.insert(obj);
	return obj;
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

void load_link_with_task_id(helper::TreeElement::SPtr l,TaskNode * task_from,TaskNode * task_to) {
    if (l->Attribute("in")) {
        if (BaseDataLinkIn::SPtr dataLinkIn =  task_from->getInputLink(std::string( l->Attribute("in"))).lock()) { //If it is an input link
            if (l->Attribute("link_inout")) {
                BaseDataLinkInOut::SPtr dataLinkInOut_To =  task_to->getInOutputLink(l->Attribute("link_inout")).lock();
                if(dataLinkInOut_To && dataLinkIn->canConnect(dataLinkInOut_To->getTypeInfo())) dataLinkIn->connect(dataLinkInOut_To.get());
                else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to " << l->Attribute("link_inout") << std::endl;
            } else if (l->Attribute("link_out")) {
                BaseDataLinkContainer::SPtr dataContainerOut_To =  task_to->getOutputData(l->Attribute("link_out")).lock();
                if(dataContainerOut_To && dataLinkIn->canConnect(dataContainerOut_To->getTypeInfo())) dataLinkIn->connect(dataContainerOut_To.get());
                else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to " << l->Attribute("link_out") << std::endl;
            } else {
                std::cerr << "Cannot connect " << dataLinkIn->getName() << " to task without link_inout or link_out attribute " << std::endl;
            }
        } else {
            std::cerr << "Cannot find inputlink with name " << l->Attribute("in") << std::endl;
        }
    } else if (l->Attribute("inout")) {
        if(BaseDataLinkInOut::SPtr dataLinkInOut =  task_from->getInOutputLink(l->Attribute("inout")).lock()) {//If it is an inout link
            if (l->Attribute("link_inout")) {
                BaseDataLinkInOut::SPtr dataLinkInOut_To =  task_to->getInOutputLink(l->Attribute("link_inout")).lock();
                if(dataLinkInOut_To && dataLinkInOut->canConnect(dataLinkInOut_To->getTypeInfo())) dataLinkInOut->connect(dataLinkInOut_To.get());
                else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to " << l->Attribute("link_inout") << std::endl;
            } else if (l->Attribute("link_out")) {
                BaseDataLinkContainer::SPtr dataContainerOut_To =  task_to->getOutputData(l->Attribute("link_out")).lock();
                if(dataContainerOut_To && dataLinkInOut->canConnect(dataContainerOut_To->getTypeInfo())) dataLinkInOut->connect(dataContainerOut_To.get());
                else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to " << l->Attribute("link_out") << std::endl;
            } else {
                std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to task without link_inout or link_out attribute " << std::endl;
            }
        } else {
            std::cerr << "Cannot find inoutputlink with name " << l->Attribute("inout") << std::endl;
        }
    } else if (l->Attribute("signal")) {
        if(Signal::SPtr signal = task_from->getSignal(l->Attribute("signal")).lock()) {
            if (l->Attribute("link_out"))
            {
                BaseDataContainer::SPtr data_Out = task_to->getOutputData(l->Attribute("link_out")).lock();
                if (data_Out && signal->canConnect(data_Out->getTypeInfo())) signal->connect(data_Out.get());
                else std::cerr << "Cannot connect " << signal->getName() << " to " << l->Attribute("link_out") << std::endl;
            }
            else if(l->Attribute("link_inout"))
            {
                BaseDataLinkInOut::SPtr data_Out = task_to->getInOutputLink(l->Attribute("link_inout")).lock();
                if (data_Out && signal->canConnect(data_Out->getTypeInfo())) signal->connect(data_Out.get());
                else std::cerr << "Cannot connect " << signal->getName() << " to " << l->Attribute("link_inout") << std::endl;
            }
            else std::cerr << "Cannot connect " << signal->getName() << " to task without link_out attribute " << std::endl;
        } else {
            std::cerr << "Cannot find signal with name " << l->Attribute("signal") << std::endl;
        }
    } else if (l->Attribute("ListInput")) {
        if(BaseDataListInput::SPtr list =  task_from->getDataListInput(l->Attribute("ListInput")).lock()) {
            if (l->Attribute("link_out")) {
                BaseDataContainer::SPtr data_Out = task_to->getOutputData(l->Attribute("link_out")).lock();
                if (data_Out && list->canConnect(data_Out->getTypeInfo())) list->connect(data_Out.get());
                else std::cerr << "Cannot connect " << list->getName() << " to " << l->Attribute("link_out") << std::endl;
            } else std::cerr << "Cannot connect " << list->getName() << " to task without link_out attribute " << std::endl;
        } else {
            std::cerr << "Cannot find DataListInput with name " << l->Attribute("ListInput") << std::endl;
        }
    } else {
        std::cerr << "No in/inout/signal attribut in the connection of task" << std::endl;
    }
}

void load_link_with_data_id(helper::TreeElement::SPtr l,TaskNode * task,BaseDataNode::SPtr dataNode) {
    if (l->Attribute("in")) {
        if (BaseDataLinkIn::SPtr dataLinkIn =  task->getInputLink(l->Attribute("in")).lock()) { //If it is an input link
            if (dataLinkIn->canConnect(dataNode->getTypeInfo())) dataLinkIn->connect(dataNode.get());
            else std::cerr << "Cannot connect " << dataLinkIn->getName() << " to data " << dataNode->getName() << std::endl;
        } else {
            std::cerr << "Cannot find linkin with name " << l->Attribute("in") << std::endl;
        }
    } else if (l->Attribute("out")) {
        if(BaseDataLinkOut::SPtr dataLinkOut = task->getOutputLink(l->Attribute("out")).lock()) { //If it is an output link
            if(dataNode && dataLinkOut->canConnect(dataNode->getTypeInfo())) dataLinkOut->connect(dataNode.get());
            else std::cerr << "Cannot connect " << dataLinkOut->getName() << " to data " << dataNode->getName() << std::endl;
        } else {
            std::cerr << "Cannot find linkout with name " << l->Attribute("out") << std::endl;
        }
    } else if (l->Attribute("inout")) {
        if(BaseDataLinkInOut::SPtr dataLinkInOut = task->getInOutputLink(l->Attribute("inout")).lock()) {//If it is an inout link
            if(dataNode && dataLinkInOut->canConnect(dataNode->getTypeInfo())) dataLinkInOut->connect(dataNode.get());
            else std::cerr << "Cannot connect " << dataLinkInOut->getName() << " to data " << dataNode->getName() << std::endl;
        } else {
            std::cerr << "Cannot find linkinout with name " << l->Attribute("inout") << std::endl;
        }
    } else if (l->Attribute("signal")) {
        if(Signal::SPtr signal = task->getSignal(l->Attribute("signal")).lock()) {
            if (dataNode && signal->canConnect(dataNode->getTypeInfo())) signal->connect(dataNode.get());
            else std::cerr << "Cannot connect " << signal->getName() << " to data " << dataNode->getName() << std::endl;
        } else {
            std::cerr << "Cannot find signal with name " << l->Attribute("signal") << std::endl;
        }
    } else if (l->Attribute("ListInput")) {
        if(BaseDataListInput::SPtr list = task->getDataListInput(l->Attribute("ListInput")).lock()) {
            if (dataNode && list->canConnect(dataNode->getTypeInfo())) list->connect(dataNode.get());
            else std::cerr << "Cannot connect " << list->getName() << " to data " << dataNode->getName() << std::endl;
        } else {
            std::cerr << "Cannot find list with name " << l->Attribute("ListInput") << std::endl;
        }
    }
}

void load_link_with_link(helper::TreeElement::SPtr l,TaskNode * task,Context * ctx) {
    std::cerr << "Warning use linked as key word (no id) resave your scene, soon, it will not be supported. " << std::endl;

    std::string linked = std::string( l->Attribute("linked"));

    BaseDataLinkIn::SPtr    dataLinkIn =  task->getInputLink(l->Attribute("name")).lock();
    BaseDataLinkOut::SPtr   dataLinkOut =  task->getOutputLink(l->Attribute("name")).lock();
    BaseDataLinkInOut::SPtr dataLinkInOut =  task->getInOutputLink(l->Attribute("name")).lock();
    Signal::SPtr            signal =  task->getSignal(l->Attribute("name")).lock();
    if(dataLinkIn) //If it is an input link
    {
        std::string::size_type pointPose = linked.find('.');
        if( pointPose != std::string::npos) //If the linked node is an inout link
        {
            core::TaskNode::SPtr taskTo = ctx->getGlobalTask(linked.substr(0,pointPose)).lock(); //Find the owner of the linked inout link
            if(taskTo) {
                BaseDataLinkInOut::SPtr dataLinkInOut_To =  taskTo->getInOutputLink(linked.substr(pointPose+1)).lock();
                BaseDataLinkContainer::SPtr dataContainerOut_To = taskTo->getOutputData(linked.substr(pointPose+1)).lock();

                if(dataLinkInOut_To && dataLinkIn->canConnect(dataLinkInOut_To->getTypeInfo())) dataLinkIn->connect(dataLinkInOut_To.get());
                else if(dataContainerOut_To && dataLinkIn->canConnect(dataContainerOut_To->getTypeInfo())) dataLinkIn->connect(dataContainerOut_To.get());
            }
        }
        else //If the linked node is a data
        {
            core::BaseDataNode::SPtr dataNode = ctx->getGlobalData(linked).lock(); //Find the owner of the linked inout link

            if(dataNode) {
                if (dataLinkIn->canConnect(dataNode->getTypeInfo()))
                    dataLinkIn->connect(dataNode.get());
            }
        }
    }
    else if(dataLinkOut) //If it is an output link
    {
        core::BaseDataNode::SPtr dataNode = ctx->getGlobalData(linked).lock(); //Find the owner of the linked inout link
        if(dataNode) {
            if (dataLinkOut->canConnect(dataNode->getTypeInfo()))
                dataLinkOut->connect(dataNode.get());
        }
    }
    else if(dataLinkInOut) //If it is an inout link
    {
        std::string::size_type pointPose = linked.find('.');
        if( pointPose != std::string::npos) //If the linked node is another inout link
        {
            core::TaskNode::SPtr taskTo = ctx->getGlobalTask(linked.substr(0,pointPose)).lock(); //Find the owner of the linked inout link
            if(taskTo)
            {
                BaseDataLinkInOut::SPtr dataLinkInOut_To = taskTo->getInOutputLink(linked.substr(pointPose+1)).lock();
                BaseDataLinkContainer::SPtr dataContainerOut_To = taskTo->getOutputData(linked.substr(pointPose+1)).lock();

                if(dataLinkInOut_To && dataLinkInOut->canConnect(dataLinkInOut_To->getTypeInfo())) dataLinkInOut->connect(dataLinkInOut_To.get());
                else if(dataContainerOut_To && dataLinkInOut->canConnect(dataContainerOut_To->getTypeInfo())) dataLinkInOut->connect(dataContainerOut_To.get());
            }
        }
        else //If the linked node is a data
        {
            core::BaseDataNode::SPtr dataNode = ctx->getGlobalData(linked).lock(); //Find the owner of the linked inout link
            if(dataNode) {
                if (dataLinkInOut->canConnect(dataNode->getTypeInfo()))
                    dataLinkInOut->connect(dataNode.get());
            }
        }
    }
    else if(signal)
    {
        std::stringstream ss(linked);
        std::vector<std::string> tokens;
        ss >> tokens;
        for (auto token : tokens)
        {
//						std::string token = s.substr(0, pos);
//						s.erase(0, pos + 1);
            if (token=="~")
                continue;

            token = token.substr(token.find_first_not_of(' '));
            token = token.substr(0,token.find_first_of(' '));


            std::string::size_type pointPose = token.find('.');
            if (pointPose != std::string::npos) //If the linked node is another inout link
            {
                core::TaskNode::SPtr taskTo = ctx->getGlobalTask(token.substr(0,pointPose)).lock(); //Find the owner of the linked inout link

                if (taskTo) {
                    BaseDataContainer::SPtr data_Out = taskTo->getOutputData(token.substr(pointPose + 1)).lock();
                    if (data_Out && signal->canConnect(data_Out->getTypeInfo())) {
                        signal->connect(data_Out.get());
                    } else {
                        std::cout << "Signal link in '" << token << "' invalid." << std::endl;
                    }
                } else {
                    std::cout << "Signal link in '" << token << "' invalid." << std::endl;
                }
            } else {
                core::BaseDataNode::SPtr dataTo  = ctx->getGlobalData(token.substr(0,pointPose)).lock(); //Find the owner of the linked inout link

                if (dataTo && signal->canConnect(dataTo->getTypeInfo())) {
                    signal->connect(dataTo.get());
                } else {
                    std::cout << "Signal link in '" << token << "' invalid." << std::endl;
                }
            }
        }
    }
}

void load_task_connection(helper::TreeElement::SPtr l,TaskNode * task,Context * ctx) {

    if (l->Attribute("task_id")) {
        size_t linked_id;
        std::stringstream ss(l->Attribute("task_id"));
        ss>>linked_id;
        TaskNode::SPtr task_to = ctx->getGlobalTask(linked_id).lock();

        if (task_to) {
            load_link_with_task_id(l,task,task_to.get());
            return;
        } else std::cerr << "Cannot find task with id = " << l->Attribute("node_id") << std::endl;
    } else if (l->Attribute("data_id")) {
        size_t linked_id;
        std::stringstream ss(l->Attribute("data_id"));
        ss>>linked_id;
        BaseDataNode::SPtr dataNode = ctx->getGlobalData(linked_id).lock();

        if (dataNode) {
            load_link_with_data_id(l,task,dataNode);
            return;
        } else std::cerr << "Cannot find object with id = " << l->Attribute("node_id") << std::endl;

    }

    std::cerr << "Cannot load connection" << std::endl;
}

//Recursive too
void initTasks(Context * ctx)
{
    for (auto taskIt = ctx->getTasks().begin(); taskIt != ctx->getTasks().end(); ++taskIt)
    {
        (*taskIt)->init();
    }
    for (auto contextIt = ctx->getContexts().begin(); contextIt != ctx->getContexts().end(); ++contextIt)
    {
        initTasks((*contextIt).get());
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
        if (std::string(e->Value()) == std::string("RequiredPlugin")) {
            if(e->Attribute("plugin")==NULL) continue;
            assist::core::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
        }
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
                dataNode = ctx->getGlobalData(id).lock();
            } else {
                std::cerr << "Warning loading object without id. It will not be supported soon" << std::endl;
                std::string dataName = std::string( e->Attribute("name"));
                dataNode = ctx->getGlobalData(dataName).lock();
            }

            if(dataNode)
                dataNode->internalData().setXmlElements(e);
            else
                std::cout<<"XmlLoader ERROR : could not find data with id "<<e->Attribute("id")<<" while loading the view."<<std::endl;
        }
        else if (std::string(e->Value()) == std::string("ContextNode"))
        {//Context
            ContextNode::SPtr context=NULL;
            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                context = ctx->getGlobalContext(id).lock();
            } else {
                std::cerr << "Warning loading object without id. It will not be supported soon" << std::endl;
                std::string dataName = std::string( e->Attribute("name"));
                context = ctx->getGlobalContext(dataName).lock();
            }

            if(context) context->internalData().setXmlElements(e);
            else std::cout<<"XmlLoader ERROR : could not find context with id "<<e->Attribute("id")<<" while loading the view."<<std::endl;

        }
        else
        {//Task node

            TaskNode::SPtr task;
            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                task = ctx->getGlobalTask(id).lock();
            } else {
                std::cerr << "Warning loading object without id. It will not be supported soon" << std::endl;
                std::string dataName = std::string( e->Attribute("name"));
                task = ctx->getGlobalTask(dataName).lock();
            }

            if(task) task->internalData().setXmlElements(e);
            else std::cout<<"XmlLoader ERROR : could not find task with id "<<e->Attribute("id")<<" while loading the view."<<std::endl;

        }

    }

    return true;

}

//Recursive method
void Context::createNodesFromXML(helper::TreeElement::SPtr rootElement, Context *ctx)
{
    //First pass (creation of every node)
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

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

            for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
                if (it->first == "classname") continue;
                if (it->first == "template") continue;
                if (it->first == "value") continue;
                if (it->first == "id") continue;

                arg.setAttribute(it->first,it->second);
            }

//            core::BaseDataNode* dataNode = core::utils::getObjectFromName(arg.getAttribute("name"),ctx->getDatas()); //Find corresponding data and connect

//            if(!dataNode) //If the data doesn't already exist (might exist if plugin loading add data to the context)
//            {
            core::BaseDataNode::SPtr dataNode = ctx->createData(&arg).lock();
            if (! dataNode)
            {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }
//            }

            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                dataNode->setId(id);
            }
        }
        else if(std::string(e->Value()) == std::string("ContextNode")) //If it is a ContextNode
        {
            assist::core::BaseObjectDescription arg;


            for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
                if (it->first == "classname") continue;
                if (it->first == "template") continue;
                if (it->first == "value") continue;
                if (it->first == "id") continue;

                arg.setAttribute(it->first,it->second);
            }

            auto context = ctx->createContext(&arg).lock();
            if (! context)
            {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }

            createNodesFromXML(e,context.get());

            if (e->Attribute("id")) {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss>>id;
                context->setId(id);
            }
        }
        else //It is a Task Node
        {
            assist::core::BaseObjectDescription arg;
            arg.className = e->Value();
            if (e->Attribute("template")) arg.templateName = e->Attribute("template");
            if (e->Attribute("namespace")) arg.namespaceName = e->Attribute("namespace");

            for (auto it=e->attributes().cbegin();it!=e->attributes().cend();it++) {
                if (it->first == "template") continue;
                if (it->first == "value") continue;
                if (it->first == "id") continue;

                arg.setAttribute(it->first,it->second);
            }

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
        }
    }

}

void Context::createLinksFromXML(helper::TreeElement::SPtr rootElement, Context *ctx) {
    //Second pass (links creation)
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("DataNode")) continue;
        if (std::string(e->Value()) == std::string("ContextNode"))
        {
            createLinksFromXML(e, ctx); //Keep the root context to make global research
        }

        TaskNode::SPtr task;/*ctx->getGlobalTask(id);*/
        if (e->Attribute("id"))
        {
            size_t id;
            std::stringstream ss(e->Attribute("id"));
            ss >> id;
            task = ctx->getGlobalTask(id).lock();

        }
        else
        {
            task = ctx->getGlobalTask(std::string(e->Attribute("name"))).lock();
        }

        if(task)
        {
            for (auto it=e->childs().cbegin();it!=e->childs().cend();it++) {
                helper::TreeElement::SPtr l = *it;

                if (l->Value()==std::string("Connection")) {
                    load_task_connection(l,task.get(),ctx);
                } else {
                    load_link_with_link(l,task.get(),ctx);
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
                dataNode = ctx->getGlobalData(id).lock();
            }
            else
            {
                dataNode = ctx->getGlobalData(std::string(e->Attribute("name"))).lock();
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

    //First we export datas
    for (auto it=datas.cbegin();it!=datas.cend();it++)
    {
        BaseDataNode::SPtr object = *it;

        helper::TreeElement::SPtr component = helper::TreeElement::create("DataNode");
        component->setAttribute("classname", object->getClassName().c_str());

        for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
            auto d = (*itd);

            component->setAttribute(d->getName(), d->getValueString());
        }

        if (! object->getTemplateName().empty())
            component->setAttribute("template", object->getTemplateName().c_str());
        if (! object->getNamespaceName().empty())
            component->setAttribute("namespace", object->getNamespaceName().c_str());
        if(object->saveValue())
            component->setAttribute("value",object->getValueString());

        component->setAttribute("id",object->getId());

        node->insertEndChild(component);
    }

    //Then we export task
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


        for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
            auto d = (*itd);
            component->setAttribute(d->getName(), d->getValueString());
        }

        component->setAttribute("id",object->getId());

        //Do input links
        for (auto itd=object->getInputLinks().cbegin();itd!=object->getInputLinks().cend();itd++) {
            auto d = (*itd);
            helper::TreeElement::SPtr inputLink = helper::TreeElement::create("Connection");

            inputLink->setAttribute("in", d->getName());

            if(d->isConnected()) {
                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                BaseDataLinkContainer* dataLinkContainerPtr;
                if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) { //Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("data_id",dataNodePtr->getId());
                    component->insertEndChild(inputLink);
                } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("task_id",dataLinkInOutPtr->getOwner()->getId());
                    inputLink->setAttribute("link_inout",dataLinkInOutPtr->getName());
                    component->insertEndChild(inputLink);
                } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("task_id",dataLinkContainerPtr->getOwner()->getId());
                    inputLink->setAttribute("link_out",dataLinkContainerPtr->getName());
                    component->insertEndChild(inputLink);
                }
            }
        }

        //Do output links
        for (auto itd=object->getOutputLinks().cbegin();itd!=object->getOutputLinks().cend();itd++) {
            auto d = (*itd);
            helper::TreeElement::SPtr inputLink = helper::TreeElement::create("Connection");

            inputLink->setAttribute("out", d->getName());

            if(d->isConnected()) {
                if(BaseDataNode* dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked())) {
                    inputLink->setAttribute("data_id",dataNodePtr->getId());
                    component->insertEndChild(inputLink);
                }
            }
        }


        //Do output links
        for (auto itd=object->getInOutputLinks().cbegin();itd!=object->getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            helper::TreeElement::SPtr inputLink = helper::TreeElement::create("Connection");

            inputLink->setAttribute("inout", d->getName());

            if(d->isConnected()) {
                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                BaseDataLinkContainer* dataLinkContainerPtr;
                if((dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("data_id",dataNodePtr->getId());
                    component->insertEndChild(inputLink);
                } else if((dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("task_id",dataLinkInOutPtr->getOwner()->getId());
                    inputLink->setAttribute("link_inout",dataLinkInOutPtr->getName());
                    component->insertEndChild(inputLink);
                } else if((dataLinkContainerPtr = dynamic_cast<BaseDataLinkContainer*>(d->getLinked()))) {//Optimization to avoid doing all the dynamic casts
                    inputLink->setAttribute("task_id",dataLinkContainerPtr->getOwner()->getId());
                    inputLink->setAttribute("link_out",dataLinkContainerPtr->getName());
                    component->insertEndChild(inputLink);
                }

            }
        }

        //Do signalIn links
        for (auto itd=object->getSignal().cbegin();itd!=object->getSignal().cend();itd++) {
            auto d = (*itd);

            for(BaseDataContainer* sig : d->getLinked())
            {
                helper::TreeElement::SPtr sigInputLink = helper::TreeElement::create("Connection");
                sigInputLink->setAttribute("signal", d->getName());
                if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                    sigInputLink->setAttribute("task_id",dlc->getOwner()->getId());
                    sigInputLink->setAttribute("link_out",sig->getName());
                    component->insertEndChild(sigInputLink);
                }
                else if (BaseDataLinkInOut * dlio = dynamic_cast<BaseDataLinkInOut*>(sig))
                {
                    sigInputLink->setAttribute("task_id",dlio->getOwner()->getId());
                    sigInputLink->setAttribute("link_inout",sig->getName());
                    component->insertEndChild(sigInputLink);
                }
                else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
                    sigInputLink->setAttribute("data_id",dc->getId());
                    component->insertEndChild(sigInputLink);
                }
            }
        }


        //Do datalist links
        for (auto itd=object->getDataListInput().cbegin();itd!=object->getDataListInput().cend();itd++) {
            auto d = (*itd);

            for(BaseDataContainer* sig : d->getLinked())
            {
                helper::TreeElement::SPtr sigInputLink = helper::TreeElement::create("Connection");
                sigInputLink->setAttribute("ListInput", d->getName());
                if (BaseDataLinkContainer * dlc = dynamic_cast<BaseDataLinkContainer*>(sig)) {
                    sigInputLink->setAttribute("task_id",dlc->getOwner()->getId());
                    sigInputLink->setAttribute("link_out",sig->getName());
                    component->insertEndChild(sigInputLink);
                } else if (BaseDataNode * dc = dynamic_cast<BaseDataNode*>(sig)) {
                    sigInputLink->setAttribute("data_id",dc->getId());
                    component->insertEndChild(sigInputLink);
                }

            }
        }

        node->insertEndChild(component);
    }

    //Then we export task
    for (auto it=ctx->getContexts().cbegin();it!=ctx->getContexts().cend();it++)
    {
        helper::TreeElement::SPtr component = helper::TreeElement::create("ContextNode");
        for (auto itd=(*it)->getParams().cbegin();itd!=(*it)->getParams().cend();itd++) {
            auto d = (*itd);
            component->setAttribute(d->getName(), d->getValueString());
        }
        component->setAttribute("id",(*it)->getId());

        saveContextToXML(component, (*it).get());
        node->insertEndChild(component);
    }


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
    const auto & contexts = ctx->getContexts();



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
    //Then we export context
    for (auto it=contexts.cbegin();it!=contexts.cend();it++)
    {
        helper::TreeElement::SPtr _elem = helper::TreeElement::create("ContextNode");
        _elem->setAttribute("id", (*it)->getId());

        saveNodeInternalData((*it)->internalData() ,node,_elem);

        saveContextViewToXML(node,(*it).get());

    }

}
}
