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

bool Context::doLoadXML(const std::string & filename) {
    helper::TreeElement::SPtr rootElement;

    if (! helper::XmlLoader::load_document(rootElement,filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    assist::core::helper::FileRepository::setScenePath(filename);

    clear();
//    ctx->internalData().clear();

    //load plugins
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        // get the name attribute of student
        if (e->Value() != std::string("RequiredPlugin")) continue;

        if (e->Attribute("plugin")) assist::core::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
        else if (e->Attribute("pluginName")) assist::core::helper::PluginRepository::load_plugin(e->Attribute("pluginName"));
    }

    //Recursive for every context
    createNodesFromXML(rootElement);

    //Last pass to initialize the datas
    initializeDataFromXML(rootElement);

    initContext(this);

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

void Context::load_data(helper::TreeElement::SPtr e,size_t g,std::vector<ConnectionLoading::SPtr> & connections) {
    assist::core::BaseObjectDescription arg;

    e->getAttribute("classname",arg.className);
    e->getAttribute("template",arg.templateName);
    e->getAttribute("namespace",arg.namespaceName);

    core::BaseNode::SPtr dataNode = createNode(&arg);
    if (! dataNode) {
        std::cerr << "Error cannot create Data with type " << arg.className << std::endl;
        return ;
    }

    if (e->Attribute("id")) e->getAttribute("id",dataNode->m_id);

    dataNode->m_group_id = g;
    dataNode->load_object(e,connections);
    addNode(dataNode);
}

void Context::load_task(helper::TreeElement::SPtr e,size_t g,std::vector<ConnectionLoading::SPtr> & connections) {
    assist::core::BaseObjectDescription arg;
    arg.className = e->Value();

    e->getAttribute("template",arg.templateName );
    e->getAttribute("namespace",arg.namespaceName);

    core::BaseNode::SPtr obj = createNode(&arg);

    if (obj == NULL) {
        std::cerr << "Error cannot create Task with type " << arg.className << std::endl;
        return;
    }

    if (e->Attribute("id")) e->getAttribute("id",obj->m_id);

    obj->m_group_id = g;
    obj->load_object(e,connections);
    addNode(obj);
}

void Context::load_group(helper::TreeElement::SPtr e, size_t g,std::vector<ConnectionLoading::SPtr> & connections) {
    auto obj = createGroup();

    if (e->Attribute("id")) e->getAttribute("id",obj->m_id);
    obj->m_group_id = g;
    obj->load_object(e,connections);
    addNode(obj);
}

void Context::load_treeElement(helper::TreeElement::SPtr e, size_t g,std::vector<ConnectionLoading::SPtr> & connections) {
    if (std::string(e->Value()) == std::string("RequiredPlugin")) return;
//    if (std::string(e->Value()) == std::string("Connection")) return;

    if(std::string(e->Value()) == std::string("DataNode")) {
        load_data(e,g,connections);
    } else if(std::string(e->Value()) == std::string("Group")) { //If it is a DataNode
        load_group(e,g,connections);
    } else if(std::string(e->Value()) == std::string("Connection")) { //If it is a DataNode
        connections.push_back(ConnectionLoading::create(e));
    } else { //It is a Task Node
        load_task(e,g,connections);
    }
}

//Recursive method
void Context::createNodesFromXML(helper::TreeElement::SPtr rootElement)
{
    std::vector<ConnectionLoading::SPtr> connections;

    //First pass (creation of every node)
    for (unsigned i=0;i<rootElement->childs().size();i++) {
        helper::TreeElement::SPtr e = rootElement->childs()[i];
        load_treeElement(e,0,connections);
    }

    //load connection untile at least a new one is loaded
    bool new_connection = true;
    while (new_connection) {
        new_connection = false;
        for (unsigned i=0;i<connections.size();i++)
            new_connection |= connections[i]->load();
    }


    for (unsigned i=0;i<connections.size();i++) {
        if (! connections[i]->isLoaded()) {
            std::cerr << "Cannot load connection :" << *(connections[i].get()) << std::endl;
        }
    }
}

void Context::initializeDataFromXML(helper::TreeElement::SPtr rootElement) {
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        helper::TreeElement::SPtr e = *it;

        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("ContextNode"))
        {
            initializeDataFromXML(e); //Keep the root context to make global research
        }
        if (std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
            BaseDataNode::SPtr dataNode = NULL;/*ctx->getGlobalTask(id);*/
            if (e->Attribute("id"))
            {
                size_t id;
                std::stringstream ss(e->Attribute("id"));
                ss >> id;
                dataNode = getData(id).lock();
            }
            else
            {
                dataNode = getData(std::string(e->Attribute("name"))).lock();
            }
            if (dataNode == NULL) continue;

            if(/*!(dataNode->hasWriter()) && e->Attribute("value") &&*/ e->Attribute("value"))
                dataNode->setValueString(e->Attribute("value"));
        }
    }
}

bool Context::doSaveXML(const std::string & filename) {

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
//    saveContextToXML(node);
    for (auto it=m_nodes.cbegin();it!=m_nodes.cend();it++) {
        if (it->second->getGroupId() != 0) continue;
        it->second->save_object(node);
    }

    if (! helper::XmlLoader::save_document(node,filename))
    {
        std::cout << "WARNING : Failed to save xml file ! "<<std::endl;
        return false;
    }


    std::cout << "Xml saving complete ! "<<std::endl;
    assist::core::helper::FileRepository::setScenePath(filename);

    return true;
}


//void Context::saveContextToXML(helper::TreeElement::SPtr node)
//{

//    const auto & datas = getDatas();
//    const auto & tasks  = getTasks();

//    node->insertEndChild(helper::NewLineTreeElement::create());
//    node->insertEndChild(helper::CommentTreeElement::create("Data"));

//    std::map<size_t,std::set<core::BaseNode::SPtr> > groups;

//    for (auto it=datas.cbegin();it!=datas.cend();it++) {
//        if ((*it)->getGroupId()) {
//            groups[(*it)->getGroupId()].insert(*it);
//            continue;
//        }

//        (*it)->save_object(node);
//    }

//    node->insertEndChild(helper::NewLineTreeElement::create());
//    node->insertEndChild(helper::CommentTreeElement::create("Tasks"));

//    for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
//        if ((*it)->getGroupId()) {
//            groups[(*it)->getGroupId()].insert(*it);
//            continue;
//        }

//        (*it)->save_object(node);
//    }

//    if (! groups.empty()) {
//        node->insertEndChild(helper::NewLineTreeElement::create());
//        node->insertEndChild(helper::CommentTreeElement::create("Groups"));

//        for (auto it=groups.cbegin();it!=groups.cend();it++) {
//            auto g = helper::TreeElement::create("Group");
//            g->setAttribute("id",it->first);

//            for (auto it2=it->second.cbegin();it2!=it->second.cend();it2++) {
//                (*it2)->save_object(g);
//            }

//            node->insertEndChild(g);
//        }
//    }


////    node->insertEndChild(helper::NewLineTreeElement::create());
////    node->insertEndChild(helper::CommentTreeElement::create("Connections"));

////    for (auto it=getNodes().cbegin();it!=getNodes().cend();it++) {
////        it->second->save_connection(node);
////    }
//}





}
