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
    for (auto it = ctx->getNodes().begin(); it != ctx->getNodes().end(); ++it)
    {
        (*it)->init();
    }
}

bool loadView(const std::string & filename) {
    helper::TreeElement::SPtr rootElement;
    if (! core::helper::XmlLoader::load_document(rootElement,filename)) {
        std::cout << "cannot parse view filename = " << filename << std::endl;
        return false;
    }

#ifdef ASSIST_COMPATIBILITY

    core::helper::TreeElement::SPtr backend = NULL;
    for (auto it=rootElement->childs().cbegin();it!=rootElement->childs().cend();it++) {
        core::helper::TreeElement::SPtr e = *it;

        if (e->Value() == "Menu") {
            e->setValue("MenuBar");
        } else if (e->Value() == "Context") {
            e->setValue("NodeEditor");
        } else if (e->Value() == "GlfwBackend") {
            backend = helper::TreeElement::create("Backend");
            backend->insertEndChild(e);
        }
    }
    if (backend) {
        rootElement->removeChild(backend->childs()[0]);
        rootElement->insertEndChild(backend);
    }

#endif

    core::Context::getRootContext()->internalData().loadFromXml(rootElement);

    return true;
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




    std::string viewfile;
    if(core::helper::FileRepository::getParentDirectory(filename) == "") //if empty, no / at start
    {
        viewfile = "." + core::helper::FileRepository::fileName(filename) + std::string(".view");
    }
    else
    {
        viewfile = core::helper::FileRepository::getParentDirectory(filename) + "/." +
                               core::helper::FileRepository::fileName(filename) + std::string(".view");
    }

    if(loadView(viewfile)
#ifdef ASSIST_COMPATIBILITY
            || loadView(filename + std::string(".view"))
#endif
       )
    {
        std::cout << " -> View file loaded !" << std::endl;
    }

    return true;
}


void Context::load_data(helper::TreeElement::SPtr e,size_t g) {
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

    addNode(dataNode);
    dataNode->load_object(e);
}

void Context::load_task(helper::TreeElement::SPtr e,size_t g) {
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

    addNode(obj);
    obj->load_object(e);
}

void Context::load_group(helper::TreeElement::SPtr e, size_t g) {
    GroupNode::SPtr obj(new GroupNode());
    obj->setName("DefaultGroup");

    if (e->Attribute("id")) e->getAttribute("id",obj->m_id);
    obj->m_group_id = g;

    addNode(obj);
    obj->load_object(e);
}

void Context::load_treeElement(helper::TreeElement::SPtr e, size_t g) {
    if (std::string(e->Value()) == std::string("RequiredPlugin")) return;
//    if (std::string(e->Value()) == std::string("Connection")) return;

    if(std::string(e->Value()) == std::string("DataNode")) {
        load_data(e,g);
    } else if(std::string(e->Value()) == std::string("Group")) { //If it is a DataNode
        load_group(e,g);
    } else { //It is a Task Node
        load_task(e,g);
    }
}

class ConnectionLoading {
public:

    typedef std::shared_ptr<ConnectionLoading> SPtr;

    bool isLoaded() { return m_loaded; }

    static void steal_connections(helper::TreeElement::SPtr rootElement,std::vector<ConnectionLoading::SPtr> & connections) {
        std::vector<helper::TreeElement::SPtr> toRemove;

        for (unsigned i=0;i<rootElement->childs().size();i++) {
            if (rootElement->childs()[i]->Value() == "Connection") {
                toRemove.push_back(rootElement->childs()[i]);
            } else {
                steal_connections(rootElement->childs()[i],connections);
            }
        }

        for (unsigned i=0;i<toRemove.size();i++) {
            rootElement->removeChild(toRemove[i]);
            connections.push_back(ConnectionLoading::create(toRemove[i]));
        }
    }

    static void load_connections(std::vector<ConnectionLoading::SPtr> & connections) {
        //load connection untile at least a new one is loaded
        bool new_connection = true;
        while (new_connection) {
            new_connection = false;
            for (unsigned i=0;i<connections.size();i++)
                new_connection |= connections[i]->load();
        }


    //    std::cout << "NB CONNECTIONS : " << connections.size() << std::endl;
        for (unsigned i=0;i<connections.size();i++) {
            if (! connections[i]->isLoaded()) {
                std::cerr << "Cannot load connection :" << *(connections[i].get()) << std::endl;
    //            connections[i]->printError();
            }
        }
    }

    bool load() {
        if (m_loaded) return false;

        auto src_node = core::Context::getRootContext()->getNode(m_src_id).lock();
        if (src_node == NULL) return false;

        auto dst_node = core::Context::getRootContext()->getNode(m_dst_id).lock();
        if (dst_node == NULL) return false;

        BaseConnectable * src = src_node->getConnectable(m_src_pin,m_src_type);
        if (src==NULL) return false;

        BaseConnectable * dst = dst_node->getConnectable(m_dst_pin,m_dst_type);
        if (dst==NULL) return false;

        if (m_src_type==std::string("INPUT") && m_dst_type==std::string("OUTPUT")) {
            if (src->canAddInput(dst)) {
                src->addInput(dst);
                m_loaded = true;
                return true;
            } else if (dst->canAddOutput(src)) {
                dst->addOutput(src);
                m_loaded = true;
                return true;
            }
        }

        if (m_src_type==std::string("OUTPUT") && m_dst_type==std::string("INPUT")) {
            if (src->canAddOutput(dst)) {
                src->addOutput(dst);
                m_loaded = true;
                return true;
            } else if (dst->canAddInput(src)) {
                dst->addInput(src);
                m_loaded = true;
                return true;
            }
        }

    #ifdef ASSIST_COMPATIBILITY
        //For compatibility with old param scenes
        if (src->canAddInput(dst) || dst->canAddOutput(src)) {
            src->addInput(dst);
            dst->addOutput(src);
            m_loaded = true;
            std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
            std::cerr << *this << std::endl;
            return true;
        } else if (src->canAddOutput(dst) || dst->canAddInput(src)) {
            src->addOutput(dst);
            dst->addInput(src);
            m_loaded = true;
            std::cerr << "You are using caompatibility load of connections save/reload your scene" << std::endl;
            std::cerr << *this << std::endl;
            return true;
        }
    #endif

        return false;
    }

    //void ConnectionLoading::printError() {
    //    if (m_loaded) return;

    //    auto src_node = core::Context::getRootContext()->getNode(m_src_id).lock();
    //    if (src_node == NULL) std::cerr << "NO SRC NODE" << std::endl;

    //    auto dst_node = core::Context::getRootContext()->getNode(m_dst_id).lock();
    //    if (dst_node == NULL) std::cerr << "NO DST NODE" << std::endl;

    //    BaseConnectable * src = NULL;
    //    BaseConnectable * dst = NULL;

    //    if (src_node) {
    //        src = src_node->getConnectable(m_src_pin,m_src_type);
    //        if (src == NULL) std::cerr << "NO SRC Connectable" << std::endl;
    //    }

    //    if (dst_node) {
    //        dst = dst_node->getConnectable(m_dst_pin,m_dst_type);
    //        if (dst == NULL) std::cerr << "NO DST Connectable" << std::endl;
    //    }

    //    if (src && dst) {
    //        if (! src->canAddInput(dst)) std::cerr << "CANNOT ADDINPUT " << src->getName() << " :: " << dst->getName()  << std::endl;
    //        if (! src->canAddOutput(dst)) std::cerr << "CANONT ADDOUTPUT" << std::endl;
    //    }
    //}

    static ConnectionLoading::SPtr create(size_t id, core::helper::TreeElement::SPtr e) {
        SPtr res(new ConnectionLoading());

        res->m_src_id = id;
        e->getAttribute("src_pin",res->m_src_pin);
        e->getAttribute("src_type",res->m_src_type);

        e->getAttribute("dst_id",res->m_dst_id);
        e->getAttribute("dst_pin",res->m_dst_pin);
        e->getAttribute("dst_type",res->m_dst_type);

        return res;
    }


    static ConnectionLoading::SPtr create(core::helper::TreeElement::SPtr e) {
        SPtr res(new ConnectionLoading());

        e->getAttribute("src_id",res->m_src_id);
        e->getAttribute("src_pin",res->m_src_pin);
        e->getAttribute("src_type",res->m_src_type);

        e->getAttribute("dst_id",res->m_dst_id);
        e->getAttribute("dst_pin",res->m_dst_pin);
        e->getAttribute("dst_type",res->m_dst_type);

        return res;
    }


    friend inline std::ostream& operator << ( std::ostream& out, const ConnectionLoading & c) {
        return out << " src_id:" << c.m_src_id
                   << " src_pin:" << c.m_src_pin
                   << " src_type:" << c.m_src_type
                   << " dst_id:" << c.m_dst_id
                   << " dst_pin:" << c.m_dst_pin
                   << " dst_type:" << c.m_dst_type;
    }

//    void printError();

private:
    ConnectionLoading()
    : m_src_id(0)
    , m_dst_id(0)
    , m_loaded(false)
    {}

    size_t m_src_id;
    std::string m_src_pin;
    std::string m_src_type;
    size_t m_dst_id;
    std::string m_dst_pin;
    std::string m_dst_type;
    bool m_loaded;
};

//Recursive method
void Context::createNodesFromXML(helper::TreeElement::SPtr rootElement)
{
    std::vector<ConnectionLoading::SPtr> connections;
    ConnectionLoading::steal_connections(rootElement,connections);

    //First pass (creation of every node)
    for (unsigned i=0;i<rootElement->childs().size();i++) {
        helper::TreeElement::SPtr e = rootElement->childs()[i];
        load_treeElement(e,0);
    }

    ConnectionLoading::load_connections(connections);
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
        if ((*it)->getGroupId() != 0) continue;
        (*it)->save_object(node);
    }

    if (! helper::XmlLoader::save_document(node,filename))
    {
        std::cout << "WARNING : Failed to save xml file ! "<<std::endl;
        return false;
    }


    std::cout << "Xml saving complete ! "<<std::endl;
    assist::core::helper::FileRepository::setScenePath(filename);




    std::string viewfile = core::helper::FileRepository::getParentDirectory(filename) + "/." +
                           core::helper::FileRepository::fileName(filename) + std::string(".view");

    std::cout << "Saving view in : " << viewfile << " ... " << std::endl;

    core::helper::TreeElement::SPtr node_view = core::helper::TreeElement::create("Node");

    core::Context::getRootContext()->internalData().saveToXml(node_view);

    if (! core::helper::XmlLoader::save_document(node_view,viewfile))
    {
        std::cout << "WARNING : Failed to save view file ! "<<std::endl;
        return false;
    }

    std::cout << "View saving complete ! "<<std::endl;

    return true;
}

}
