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

bool save_link(AstAttribute::SPtr attr,core::ContainerContext * ctx,
               core::BaseConnectable * connected_to, bool targetInputProxy = false) {
    if (connected_to == NULL) return false;

    // A C++ SignalRelayNode is addressed by its relay name inside the current
    // block.  Keep accepting relay.out on input, but serialize the canonical
    // short form (`solve`) and never manufacture a parent proxy for it.
    if (auto* relay = dynamic_cast<core::BaseSignalRelayNode*>(
            connected_to->getConnectableOwner())) {
        if (relay->relayOutput() == connected_to &&
            relay->getContainerContext() == ctx) {
            attr->addConnectionPath({relay->getName(), ""});
            return true;
        }
    }

    // A SOFA endpoint may have a hierarchical native AST path. Preserve it
    // only when the endpoint is in the caller's own SofaRoot context. Every
    // block boundary, including a top-level SofaRoot, must use an exported
    // proxy; otherwise a migrated scene keeps legacy root./Node/Data paths.
    const AstConnectionPath nativePath = AstGetConnectablePathFactory::invoke(connected_to);
    auto* connectedOwner = connected_to->getConnectableOwner();
    auto* rootOwnedBoundary = dynamic_cast<core::BaseNodeContext*>(connectedOwner);
    const bool rootOwnedPrivateData =
        dynamic_cast<core::DataForceCast*>(connected_to) &&
        rootOwnedBoundary && rootOwnedBoundary->getParent() == ctx;
    if (connectedOwner && !rootOwnedPrivateData &&
        !nativePath.path_node.empty() &&
        nativePath.node_attribute.find('/') != std::string::npos) {
        auto* sourceContext = connectedOwner->getContainerContext();
        if (sourceContext == ctx) {
            attr->addConnectionPath(nativePath);
            return true;
        }
    }

    if (ctx == connected_to->getConnectableOwner()->getContainerContext()) {
        // SOFA's root-owned DataForceCast has SofaRoot as its connectable
        // owner. BaseNode::getContainerContext() returns SofaRoot's *parent*,
        // so it looks like an ordinary sibling despite being private SOFA
        // Data. Route these cross-boundary output references through the
        // public proxy just like Data owned by deeper SOFA objects. This
        // guard deliberately excludes ordinary BlockNode/GroupNode params.
        if (auto* owner = dynamic_cast<core::BaseNodeContext*>(
                connected_to->getConnectableOwner())) {
            if (owner->getParent() == ctx &&
                dynamic_cast<core::DataForceCast*>(connected_to)) {
                core::BaseProxy* proxy = targetInputProxy
                    ? static_cast<core::BaseProxy*>(owner->findExportedAsInput(connected_to))
                    : static_cast<core::BaseProxy*>(owner->findExportedAsOutput(connected_to));
                if (!proxy && targetInputProxy && connected_to->isInputConnectable() &&
                    connected_to->canExportInputToContext(owner))
                    proxy = connected_to->exportInputToContext(owner, "", true);
                if (!proxy && !targetInputProxy && connected_to->isOutputConnectable() &&
                    connected_to->canExportOutputToContext(owner))
                    proxy = connected_to->exportOutputToContext(owner, "", true);
                if (proxy) {
                    attr->addConnectionPath({owner->getName(), proxy->getName()});
                    return true;
                }
                // Never fall through to the old private root Data path on a
                // *new* save. Report an unexportable connection explicitly.
                std::cerr << "[AST Save] Cannot serialize root-owned SOFA Data '"
                          << owner->getName() << "." << connected_to->getName()
                          << "' without a public "
                          << (targetInputProxy ? "input" : "output")
                          << " proxy." << std::endl;
                return false;
            }
        }
        AstConnectionPath path = AstGetConnectablePathFactory::invoke(connected_to);
        attr->addConnectionPath(path);
        return true;
    } else {
        auto lca = core::BaseNodeContext::findLCA(ctx,connected_to->getConnectableOwner()->getContainerContext());
        auto dest_ctx = connected_to->getConnectableOwner()->getContainerContext();
        // The source may itself be the LCA (for example a legacy SOFA
        // root-owned Data presented in its parent context). Do not walk past
        // the common ancestor to null while searching for a proxy boundary.
        while (dest_ctx && dest_ctx != lca && dest_ctx->getParent() != lca)
            dest_ctx = dest_ctx->getParent();

        if (auto node_ctx = dynamic_cast<core::BaseNodeContext*>(dest_ctx)) {
            core::BaseProxy* proxy = targetInputProxy
                ? static_cast<core::BaseProxy*>(node_ctx->findExportedAsInput(connected_to))
                : static_cast<core::BaseProxy*>(node_ctx->findExportedAsOutput(connected_to));

            // TEMPORARY 2026 SCENE MIGRATION SAFETY NET:
            // Old files can load a direct deep SOFA Data path before a public
            // proxy was created. A sibling may be serialized *before* its
            // SofaRoot, so SofaRoot::save() alone cannot repair such an edge.
            // For an actual existing cross-context output connection, create
            // the missing public boundary before writing the connection.
            // Never serialize the original deep path as a fallback. This
            // remains generic for dynamic BlockNode/GroupNode/SofaRoot and
            // has no effect on unconnected/private shared-memory lookups.
            if (!proxy && targetInputProxy &&
                connected_to->isInputConnectable() &&
                connected_to->canExportInputToContext(node_ctx))
                proxy = connected_to->exportInputToContext(node_ctx, "", true);
            if (!proxy && !targetInputProxy &&
                connected_to->isOutputConnectable() &&
                connected_to->canExportOutputToContext(node_ctx))
                proxy = connected_to->exportOutputToContext(node_ctx, "", true);
            if (proxy) {
                attr->addConnectionPath({node_ctx->getName(), proxy->getName()});
                return true;
            }
        }
    }
    return false;
}

template<class LINK>
bool save_link(AstAttribute::SPtr attr, core::ContainerContext * ctx,
               const std::vector<LINK*> & vec, bool targetInputProxy = false) {
    // Preserve the input/output direction for every link in a list.
    bool res = false;
    for (auto* link : vec)
        res |= save_link(attr, ctx, link, targetInputProxy);
    return res;
}

bool save_proxies(core::BaseConnectable * c,AstAttribute::SPtr attr) {
    bool res = false;
    //Export in context
    auto* owner = c ? c->getConnectableOwner() : nullptr;
    auto* node = owner ? dynamic_cast<core::BaseNodeContext*>(
        owner->getContainerContext()) : nullptr;
    // A Data owned directly by a BlockNode (notably SofaRoot) has its
    // container outside that block. Its public proxy nevertheless belongs to
    // the block itself, so look there as a second step.
    if (!node) node = dynamic_cast<core::BaseNodeContext*>(owner);
    if (node) {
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
        if (auto* status = AstSaveStatus::forData(c))
            status->setLoadedValue(attr->getValue(), c->getNbModification());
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
        const auto describeEndpoint = [](core::BaseConnectable* endpoint) {
            if (!endpoint) return std::string("<null>");
            std::ostringstream description;
            description << core::helper::NameDecoder::decodeFullName(typeid(*endpoint))
                        << " '" << endpoint->getName() << "'";
            if (auto* owner = dynamic_cast<core::BaseNode*>(
                    endpoint->getConnectableOwner())) {
                description << " owned by node '" << owner->getName() << "'";
            }
            if (auto* signal = dynamic_cast<core::BaseDataSignal*>(endpoint)) {
                description << " [data type "
                            << core::helper::NameDecoder::decodeFullName(
                                   signal->getDataTypeInfo()) << "]";
            }
            return description.str();
        };
        const auto* owner = m_link ? m_link->getConnectableOwner() : nullptr;
        const std::string ownerType = owner
            ? core::helper::NameDecoder::decodeFullName(typeid(*owner))
            : std::string("<no owner>");
        const std::string receivingEndpoint = describeEndpoint(m_link);

        auto * c=AstGetConnectableFactory::invoke(m_context,m_path);
        // A block may explicitly consume an interface exposed by one of its
        // own children (for example
        // MechanicalConstraints.constraint_containers ~ Container.accessor).
        // Deferred connection loading normally starts from the outer context,
        // where that child is deliberately private.  Resolve it locally only
        // when the outer lookup failed; this preserves ordinary scene paths
        // while making the ownership edge explicit in the block graph.
        if (!c) {
            if (auto * ownerContext = dynamic_cast<core::BaseNodeContext*>(
                    m_link ? m_link->getConnectableOwner() : nullptr))
                c = AstGetConnectableFactory::invoke(ownerContext, m_path);
        }
        if(!c) {
            error() << "cannot resolve path " << m_path
                    << " from context '"
                    << (m_context ? m_context->getName() : "<null>")
                    << "' for receiving endpoint " << receivingEndpoint
                    << " (owner type " << ownerType << ")";
            return false;
        }

        std::stringstream localError;
        const bool connected=AstConnectFactory::invoke(m_link,c,localError);

        // MIGRATION 2026: a DataForceCast owned directly by SofaRoot looks to
        // BaseConnectable as though it lived in SofaRoot's *parent* context.
        // validate_input_path() therefore sees a sibling and does not create
        // the output proxy on import. Correct that only after a real external
        // AST link has been established, never during private path lookup.
        if (connected && dynamic_cast<core::DataForceCast*>(c)) {
            auto* boundary = dynamic_cast<core::BaseNodeContext*>(
                c->getConnectableOwner());
            auto* receiver = m_link->getConnectableOwner();
            if (boundary && receiver && receiver != c->getConnectableOwner()) {
                bool receiverInside = false;
                for (auto* context = receiver->getContainerContext();
                     context; context = context->getParent()) {
                    if (context == boundary) { receiverInside = true; break; }
                }
                if (!receiverInside && c->isOutputConnectable() &&
                    !boundary->findExportedAsOutput(c))
                    c->exportOutputToContext(boundary);
            }
        }
        // Historical TS scenes referenced private SOFA Data directly in a
        // connection pin, e.g. SofaRoot0./Point/DOFs.position.  The path is
        // import-only: modern scenes use a public SofaRoot proxy alias.
        // Report the deprecation only after the real connection succeeded;
        // private read-only lookups do not pass through this loader.
        if (connected && dynamic_cast<core::DataForceCast*>(c) &&
            m_path.node_attribute.find_first_of("./") != std::string::npos &&
            (!m_context || m_context->getName() != m_path.path_node)) {
            std::cerr << "[AST Warning] Legacy direct SOFA connection path "
                      << m_path << " restored for pin '" << m_link->getName()
                      << "' without a public proxy reference. "
                         "Resave the scene to persist the SofaRoot proxy."
                      << std::endl;
        }
        if(!connected) {
            error() << "connection rejected from " << describeEndpoint(c)
                    << " to receiving endpoint " << receivingEndpoint
                    << " via path " << m_path
                    << " in context '"
                    << (m_context ? m_context->getName() : "<null>") << "'";
            const std::string reason = localError.str();
            if (!reason.empty()) error() << ": " << reason;
            else error() << ": connector returned false without a reason";
        }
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
    const bool targetInput = dynamic_cast<core::BaseDataLinkOut*>(l) ||
                             dynamic_cast<core::BaseDataListOutput*>(l);
    for (auto c : connected_to) {
        res |= save_link(attr,ctx,c,targetInput);
    }
    return res;
}

template<class LINK>
bool save_connections(LINK * l, AstAttribute::SPtr attr) {
    auto ctx = l->getConnectableOwner()->getContainerContext();
    auto connected_to = l->getLinked();
    const bool targetInput = dynamic_cast<core::BaseDataLinkOut*>(l) ||
                             dynamic_cast<core::BaseDataListOutput*>(l);
    return save_link(attr,ctx,connected_to,targetInput);
}

// Only a public pin alias can appear directly after '.' in the Assist DSL.
// Dotted internal paths (e.g. AsyncSolver.matrix) are not pin declarations.
// SOFA data paths are serialized separately as ./Node/Object.data.
inline bool is_serializable_proxy_name(const std::string& name) {
    return !name.empty() &&
           name.find_first_of("./ \t\r\n") == std::string::npos;
}

// A public proxy is a view on an endpoint *inside* the block. Its
// connectedTo() includes internal edges, which must not be written back as
// external connections of the block (or as self-references).
inline bool append_external_proxy_links(core::BaseNodeContext* group,
                                        core::BaseConnectable* endpoint,
                                        AstAttribute::SPtr attr,
                                        bool skipSelfSavingLinks = false) {
    if (!group || !endpoint || !group->getParent()) return false;
    bool added = false;
    for (auto* peer : endpoint->connectedTo()) {
        if (!peer) continue;
        auto* owner = peer->getConnectableOwner();
        if (!owner || owner == group || group->isChild(owner)) continue;

        // Link inputs and outputs both own their saved connections. In SOFA,
        // never emit the same edge in the opposite direction from its proxy.
        if (skipSelfSavingLinks &&
            (dynamic_cast<core::BaseDataLinkIn*>(peer) ||
             dynamic_cast<core::BaseDataLinkOut*>(peer) ||
             dynamic_cast<core::BaseDataLinkInOut*>(peer) ||
             dynamic_cast<core::BaseDataListInput*>(peer) ||
             dynamic_cast<core::BaseDataListOutput*>(peer) ||
             dynamic_cast<core::TaskInput_BaseConnectable*>(peer)))
            continue;

        // Serialize each candidate separately so an invalid self path can be
        // rejected without discarding a real connection to another block.
        auto candidate = AstAttribute::create(attr->getName());
        if (!save_link(candidate, group->getParent(), peer)) continue;
        for (const auto& path : candidate->getConnectionPaths()) {
            if (path.path_node == group->getName()) {
                std::cerr << "[AST Save] Ignoring self-referential proxy link on '"
                          << group->getName() << "." << attr->getName()
                          << "'." << std::endl;
                continue;
            }
            const auto& existing = attr->getConnectionPaths();
            if (std::find(existing.begin(), existing.end(), path) == existing.end())
                attr->addConnectionPath(path);
            added = true;
        }
    }
    return added;
}

template<class PROXY>
void write_proxy_connection(core::BaseNodeContext * group, AstParamContainer * child,
                            PROXY * p, bool skipSelfSavingLinks = false) {
    if (!p || p->isMultiplex()) return;
    if (!is_serializable_proxy_name(p->getName())) {
        std::cerr << "[AST Save] Ignoring internal/invalid proxy alias '"
                  << p->getName() << "' in block '" << group->getName() << "'." << std::endl;
        return;
    }
    auto attr = AstAttribute::create(p->getName());
    if (append_external_proxy_links(group, p->getConnectable(), attr,
                                    skipSelfSavingLinks))
        child->addAttribute(attr);
}

template<class MPLEX>
void write_mplex_connection(core::BaseNodeContext * group, AstParamContainer * child,
                            MPLEX * m, bool skipSelfSavingLinks = false) {
    if (!m || !is_serializable_proxy_name(m->getName())) return;

    auto attr = AstAttribute::create(m->getName());
    bool added = false;
    for (auto* p : group->inputProxies()) {
        if (p->getMultiplex() == m)
            added |= append_external_proxy_links(group, p->getConnectable(),
                                                 attr, skipSelfSavingLinks);
    }
    for (auto* p : group->outputProxies()) {
        if (p->getMultiplex() == m)
            added |= append_external_proxy_links(group, p->getConnectable(),
                                                 attr, skipSelfSavingLinks);
    }
    if (added) child->addAttribute(attr);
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

// Reset by the outermost context load; nested BlockNode and GroupNode
// loaders contribute to the same integrity check.
inline thread_local unsigned ast_failed_node_creations = 0;

template<class T>
void load_section(T * ctx, AstSectionElement * elmt);

void load_node(core::ContainerContext * ctx, AstElement * elmt) {
    AstNodeElement * node = elmt->as<AstNodeElement>();
    if (!node) return;

    assist::core::BaseObjectDescription arg;
    arg.className = remove_spaces(node->getClassName());

    auto attr_template = node->getAttribute("template");
    if (attr_template) arg.templateName = remove_spaces(attr_template->getValue());

    auto attr_namespace = node->getAttribute("namespace");
    if (attr_namespace) arg.namespaceName = remove_spaces(attr_namespace->getValue());

    // Old ASSIST XML serializations wrapped the complete component graph in
    // an attribute-free <Node>. It is a document container, not a runtime
    // component. Preserve every child at the current context level; a named,
    // attributed or qualified Node is still handled by the object factory.
    if (arg.className == "Node" && arg.templateName.empty() &&
        arg.namespaceName.empty() && node->getAttributes().empty()) {
        for (const auto& section : node->getSections())
            load_section(ctx, section.get());
        return;
    }

    core::BaseNode::SPtr obj = core::ObjectFactoryBase::create(&arg, ctx);

    if (obj == NULL) {
        ++ast_failed_node_creations;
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
