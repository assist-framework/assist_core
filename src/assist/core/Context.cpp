#include <assist/core/Context.h>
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
    while (m_data.size()) {
        m_data.erase(m_data.begin());
    }
    while (m_tasks.size()) {
        m_tasks.erase(m_tasks.begin());
    }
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
void initContext(Context * ctx)
{
    for (auto it = ctx->getDatas().begin(); it != ctx->getDatas().end(); ++it)
    {
        (*it)->init();
    }

    for (auto it = ctx->getTasks().begin(); it != ctx->getTasks().end(); ++it)
    {
        (*it)->init();
    }
}

bool Context::loadXML(const std::string & filename,Context * ctx/*, bool initAsynch*/ )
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

        if (e->Attribute("plugin")) assist::core::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
        else if (e->Attribute("pluginName")) assist::core::helper::PluginRepository::load_plugin(e->Attribute("pluginName"));
    }

    //Recursive for every context
    createNodesFromXML(rootElement,ctx);

    //Recursive too
    createLinksFromXML(rootElement,ctx);

    //Last pass to initialize the datas
    initializeDataFromXML(rootElement,ctx);


//    if(initAsynch)
//    {    //may need to be init asynch to avoid segfault for openGL components coming from sofa
//        assist::core::helper::Scheduler::executeLater(
//        [ctx]()
//        {
//            initContext(ctx);
//        });
//    }
//    else
//    {
        initContext(ctx);
//    }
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
//                if (it->first == "namespace") continue;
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

            obj->load_object(e);
        }
    }

}

void createLinks_internal_recursive(std::set<helper::TreeElement::SPtr> & connections_to_process, Context *ctx) {
    std::set<helper::TreeElement::SPtr> process_later;
    bool redo_connections = false;

    //Second pass (links creation)
    for (auto it=connections_to_process.cbegin();it!=connections_to_process.cend();it++) {
        helper::TreeElement::SPtr e = *it;

        const char * _src_id = e->Attribute("src_id");
        if (! _src_id) {
            process_later.insert(e);
            continue;
        }

        size_t src_id;
        std::stringstream ss_src(_src_id);
        ss_src >> src_id;

        core::TaskNode::SPtr task = ctx->getTask(src_id).lock();
        if (! task) {
            process_later.insert(e);
            continue;
        }

        if (task->load_connection(e)) redo_connections = true;
        else process_later.insert(e);
    }

    if (redo_connections) {
        if (!process_later.empty()) {
            //redo connection since previous connections may have initiated tasks and potentially created tasks
            //we try to create connections until there are no new connections activated
//            std::cout << "REDO CONNECTSIONS " << std::endl;
            createLinks_internal_recursive(process_later,ctx);
        }
    } else {
        for (auto it = process_later.cbegin();it!=process_later.cend();it++) {

            std::cerr << "Cannot create connection with params : " << std::endl;
            for (auto itc = (*it)->attributes().cbegin();itc!=(*it)->attributes().cend();itc++) {
                std::cerr << "-" << itc->first << "=" << itc->second << std::endl;
            }
        }
    }
}

void Context::createLinksFromXML(helper::TreeElement::SPtr rootElement, Context *ctx) {
    std::set<helper::TreeElement::SPtr> connections;

    //Second pass (links creation)
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        if (std::string((*it)->Value()) == std::string("Connection"))
            connections.insert(*it);
    }

    createLinks_internal_recursive(connections,ctx);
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


    for (auto it=datas.cbegin();it!=datas.cend();it++) {
        (*it)->save_object(node);
    }

    node->insertEndChild(helper::NewLineTreeElement::create());
    node->insertEndChild(helper::CommentTreeElement::create("Tasks"));

    for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
        (*it)->save_object(node);
    }

    node->insertEndChild(helper::NewLineTreeElement::create());
    node->insertEndChild(helper::CommentTreeElement::create("Connections"));


    for (auto it=datas.cbegin();it!=datas.cend();it++) {
        (*it)->save_connection(node);
    }

    for(auto it=ctx->getTasks().cbegin();it!=ctx->getTasks().cend();it++) {
        (*it)->save_connection(node);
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
