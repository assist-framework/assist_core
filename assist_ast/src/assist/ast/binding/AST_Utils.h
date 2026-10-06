#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/core/model/Context.h>
#include <assist/core/model/nodes/DataNode.h>
#include <assist/core/helper/Cast.h>

namespace assist::ast {

static bool addToMultiplex(core::InputProxy * proxy,const std::string & name) {
    if (auto c = dynamic_cast<core::TaskInput_BaseConnectable*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findSignalInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createSignalInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataLinkIn*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataSignal*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    } else if (auto c = dynamic_cast<core::BaseDataListInput*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkInputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    }
    return false;
}

static bool addToMultiplex(core::OutputProxy * proxy,const std::string & name) {
    if (auto c = dynamic_cast<core::BaseSignalOut*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findSignalOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createSignalOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else return false;
    } else if (auto c = dynamic_cast<core::BaseDataLinkOut*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else return false;
    } else if (auto c = dynamic_cast<core::BaseDataListOutput*>(proxy->getConnectable())) {
        if (auto * mplex = proxy->getNodeContext()->findLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        } else if (auto * mplex = proxy->getNodeContext()->createLinkOutputMultiplex(name)) {
            return mplex->addMultiplex(c);
        }
    }
    return false;
}

inline core::BaseDataSignal * ast_data_signal(core::BaseConnectable * c) {
    if (!c)
        return nullptr;

    if (auto * signal=dynamic_cast<core::BaseDataSignal*>(c))
        return signal;

    void * complete=dynamic_cast<void*>(c);
    if (!complete)
        return nullptr;

    return core::helper::AbiCast::abi_dynamic_cast<core::BaseDataSignal>(
        complete,
        typeid(*c));
}

template<class T>
static bool connect_link(T * link, core::BaseConnectable * c, std::stringstream  & error) {
    if (auto * data = dynamic_cast<core::DataForceCast*>(c)) {
        data->setForceCast(link->getDataTypeInfo());
        link->connect(data);
        data->clearForceCast();
        if (link->isConnected(data)) return true;
    } else if (auto * data = ast_data_signal(c)) {
        link->connect(data);
        if (link->isConnected(data)) return true;

        std::stringstream reason;
        link->canConnect(data,&reason);
        error << "Endpoint '" << link->getName() << "' ("
              << core::helper::NameDecoder::decodeFullName(typeid(T))
              << ") resolved data signal '" << c->getName()
              << "' but the link rejected it";
        if (!reason.str().empty())
            error << ": " << reason.str();
        error << ".";
        return false;
    }

    error << "Endpoint '" << link->getName() << "' ("
          << core::helper::NameDecoder::decodeFullName(typeid(T))
          << ") requires a data signal, but '" << c->getName() << "' is a "
          << core::helper::NameDecoder::decodeClassName(typeid(*c)) << ".";

    return false;
}

bool save_link(AstAttribute::SPtr attr,core::ContainerContext * ctx, core::BaseConnectable * connected_to) {
    if (connected_to == NULL) return false;

    if (ctx == connected_to->getConnectableOwner()->getContainerContext()) { // spectific case the node is directly in the same context as the group
        AstConnectionPath path = AstGetConnectablePathFactory::invoke(connected_to);
        attr->addConnectionPath(path);
        return true;
    } else {
        auto lca = core::BaseNodeContext::findLCA(ctx,connected_to->getConnectableOwner()->getContainerContext());
        auto dest_ctx = connected_to->getConnectableOwner()->getContainerContext();
        while (dest_ctx && dest_ctx->getParent() !=  lca) dest_ctx = dest_ctx->getParent();

        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
            auto p_out = node_ctx->findExportedAsOutput(connected_to);
            if (p_out) {
                attr->addConnectionPath({node_ctx->getName(),p_out->getName()});
                return true;
            }
        }
    }
    return false;
}

template<class LINK>
bool save_link(AstAttribute::SPtr attr,core::ContainerContext * ctx,const std::vector<LINK*> & vec) {
    //connections in context
    bool res = false;
    for (auto l : vec) {
        res |= save_link(attr,ctx,l);
    }
    return res;
}

bool save_proxies(core::BaseConnectable * c,AstAttribute::SPtr attr) {
    bool res = false;
    //Export in context
    if (auto node = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
        if (auto p = node->findExportedAsInput(c)) {
            res = true;
            attr->setInProxyExport(p->getName());

            if (auto m = p->getMultiplex()) {
                attr->setInMultiplexExport(m->getName());
            }
        }

        if (auto p = node->findExportedAsOutput(c)) {
            res = true;
            attr->setOutProxyExport(p->getName());

            if (auto m = p->getMultiplex()) {
                attr->setOutMultiplexExport(m->getName());
            }
        }
    }
    return res;
}

bool load_proxies(core::BaseConnectable * c,AstAttribute::SPtr attr) {
    bool res = false;
    if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext())) {
        if (attr->isInProxyExported()) {
            auto proxy = c->exportInputToContext(ctx,attr->getInProxyExport());
            res = true;
            if (! proxy) {
                std::cerr << "[AST Load] Cannot expose endpoint '" << c->getName()
                          << "' as input proxy '" << attr->getInProxyExport() << "'." << std::endl;
                return false;
            }
            if (attr->isInMultiplexExport()) {
                if (! addToMultiplex(proxy,attr->getInMultiplexExport())) {
                    std::cerr << "[AST Load] Cannot add input proxy '" << proxy->getName()
                              << "' to multiplex interface '" << attr->getInMultiplexExport() << "'." << std::endl;
                }
            }

        }

        if (attr->isOutProxyExported()) {
            auto proxy = c->exportOutputToContext(ctx,attr->getOutProxyExport());
            res = true;
            if (! proxy) {
                std::cerr << "[AST Load] Cannot expose endpoint '" << c->getName()
                          << "' as output proxy '" << attr->getOutProxyExport() << "'." << std::endl;
                return false;
            }
            if (attr->isOutMultiplexExport()) {
                if (! addToMultiplex(proxy,attr->getOutMultiplexExport())) {
                    std::cerr << "[AST Load] Cannot add output proxy '" << proxy->getName()
                              << "' to multiplex interface '" << attr->getOutMultiplexExport() << "'." << std::endl;
                }
            }
        }
    }
    return res;
}

bool save_value(core::BaseData * c, AstAttribute::SPtr attr) {
    if (AstSaveStatus::effectiveDecision(c)==AstSaveStatus::Decision::EXCLUDE) {
        attr->setExcluded(true);
        return true;
    }
    return AstSaveStatus::writeAstValue(c,attr);
}

bool load_value(core::BaseData * c, AstAttribute::SPtr attr) {
    if (! attr) return false;
    if (attr->hasValue()) {
        c->setValueString(attr->getValue());
        c->internalData().get_or_create<AstSaveStatus>(
            attr->getValue(), AstSaveStatus::MODE_LOADED, c->getNbModification());
        return true;
    }
    return false;
}

template<class LINK>
class TAstConnection : public AstConnection {
public:

    TAstConnection(LINK * l, core::ContainerContext * ctx, const AstConnectionPath & p)
    : m_link(l)
    , m_context(ctx)
    , m_path(p) {}

    virtual ~TAstConnection() {}

    bool do_load() override {
        auto * c=AstGetConnectableFactory::invoke(m_context,m_path);
        if(!c) {
            error() << "No connectable found with path " << m_path << " from context "
                    << (m_context ? m_context->getName() : "<null>");
            return false;
        }

        std::stringstream localError;
        const bool connected=AstConnectFactory::invoke(m_link,c,localError);
        if(!connected)
            error() << localError.str();
        return connected;

    }

private:
    LINK * m_link;
    core::ContainerContext * m_context;
    AstConnectionPath m_path;
};

template<class LINK,class AST_CONNECTION = TAstConnection<LINK>>
bool load_connections(LINK * l, core::ContainerContext * ctx, AstAttribute::SPtr attr) {
    if (attr->getConnectionPaths().empty()) return false;

    for (auto path : attr->getConnectionPaths()) {
        attr->make_connection_loading<AST_CONNECTION>(l,ctx,path);
    }

    attr->bind(l);

    return true;
}

template<class LINK,class AST_CONNECTION = TAstConnection<LINK>>
bool load_connections(LINK * l, AstAttribute::SPtr attr) {
    return load_connections<LINK,AST_CONNECTION>(l,l->getConnectableOwner()->getContainerContext(),attr);
}

template<class LINK>
bool save_connections(LINK * l, AstAttribute::SPtr attr,const std::unordered_set<core::BaseConnectable*> & connected_to) {
    auto ctx = l->getConnectableOwner()->getContainerContext();

    bool res = false;
    for (auto c : connected_to) {
        res |= save_link(attr,ctx,c);
    }
    return res;
}

template<class LINK>
bool save_connections(LINK * l, AstAttribute::SPtr attr) {
    auto ctx = l->getConnectableOwner()->getContainerContext();
    auto connected_to = l->getLinked();
    return save_link(attr,ctx,connected_to);
}

template<class PROXY>
void write_proxy_connection(core::BaseNodeContext * group, AstParamContainer * child,PROXY * p) {
    if (p->isMultiplex()) return;

    auto attr = AstAttribute::create(p->getName());
    auto add = false;
    // Proxy connections are attributes of the group node and are loaded from
    // its parent context (see load_proxy_connections). Save them in the same
    // coordinate system so external sibling nodes remain addressable.
    auto * connection_context = group->getParent();
    for (auto c : p->getConnectable()->connectedTo()) {
        add |= save_link(attr,connection_context,c);
    }
    if (add) child->addAttribute(attr);
}

template<class MPLEX>
void write_mplex_connection(core::BaseNodeContext * group, AstParamContainer * child,MPLEX * m) {
    std::unordered_set<std::string> links;

    auto attr = AstAttribute::create(m->getName());
    auto add = false;
    auto * connection_context = group->getParent();
    for (auto p : group->inputProxies()) {
        if (p->getMultiplex() != m) continue;
        for (auto c : p->getConnectable()->connectedTo()) {
            add |= save_link(attr,connection_context,c);
        }
    }
    for (auto p : group->outputProxies()) {
        if (p->getMultiplex() != m) continue;
        for (auto c : p->getConnectable()->connectedTo()) {
            add |= save_link(attr,connection_context,c);
        }
    }
    if (add) child->addAttribute(attr);
}

void load_proxy_connections(core::BaseNodeContext * ctx,AstNodeElement * elmt) {
    //Here we need to read exports (proxy and multiplex)
    for (auto p : ctx->inputProxies()) {
        if (!p->isMultiplex()) {
            auto attr = elmt->getAttribute(p->getName());
            if (! attr) continue;
            load_connections(p->getConnectable(),ctx->getParent(),attr);
        } else {
            auto attr = elmt->getAttribute(p->getMultiplex()->getName());
            if (! attr) continue;
            load_connections(p->getConnectable(),ctx->getParent(),attr);
        }
    }

    for (auto p : ctx->outputProxies()) {
        if (!p->isMultiplex()) {
            auto attr = elmt->getAttribute(p->getName());
            if (! attr) continue;
            load_connections(p->getConnectable(),ctx->getParent(),attr);
        } else {
            auto attr = elmt->getAttribute(p->getMultiplex()->getName());
            if (! attr) continue;
            load_connections(p->getConnectable(),ctx->getParent(),attr);
        }
    }
}

static std::string remove_spaces(std::string const& string) {
    std::string result(string);
    
    size_t offset = 0;
    for(size_t i = 0; i < result.size(); ++i) {
        if(result[i] == ' ') continue;
        if(offset > 0)
            result[offset] = result[i];
        ++offset;
    }
    result.resize(offset);
    return result;
}

void load_node(core::ContainerContext * ctx, AstElement * elmt) {
    AstNodeElement * node = elmt->as<AstNodeElement>();
    if (!node) return;

    assist::core::BaseObjectDescription arg;
    arg.className = remove_spaces(node->getClassName());

    auto attr_template = node->getAttribute("template");
    if (attr_template) arg.templateName = remove_spaces(attr_template->getValue());

    auto attr_namespace = node->getAttribute("namespace");
    if (attr_namespace) arg.namespaceName = remove_spaces(attr_namespace->getValue());

    core::BaseNode::SPtr obj = core::ObjectFactory::create(&arg);

    if (obj == NULL) {
        std::cerr << "[AST Load] Cannot create component of type "
            << (arg.namespaceName.empty() ? "" : arg.namespaceName + "::") 
            << arg.className
            << (arg.templateName.empty() ? "" : '<' + arg.templateName + '>');
        std::cerr << std::endl;
        return;
    }

    if (attr_template) attr_template->bind(obj.get());
    if (attr_namespace) attr_namespace->bind(obj.get());

    ctx->moveNode(obj);

    if (AstLoadFactory::invoke(obj,node))
        node->bind(obj.get());
}

template<class T>
void load_section(T * ctx, AstSectionElement * elmt) {
    elmt->load(ctx);
    elmt->bind(ctx);
    for (auto e : elmt->getChilds()) {
        if (auto section = std::dynamic_pointer_cast<AstSectionElement>(e)) load_section(ctx,section.get());
        else if (auto node = std::dynamic_pointer_cast<AstNodeElement>(e)) load_node(ctx,node.get());
    }
}


}
