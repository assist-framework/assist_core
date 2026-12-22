#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/core/model/nodes/DataNode.h>

namespace assist::ast {

namespace AST_BlockNode {

    // A BlockNode public pin is itself a proxy to one of the block's internal
    // connectables.  When that public pin is exported once more by the parent
    // GroupNode, the generic BaseNode persistence cannot see the second
    // boundary: the underlying connectable still belongs to the BlockNode.
    //
    // Persist that re-export explicitly on the BlockNode public pin:
    //
    //     PointTopology : PointTopology
    //         .elmts > points
    //
    // This stays completely generic: no knowledge of topology classes or pin
    // names is required.
    static void save_parent_proxy_exports(core::BaseNodeContext * block, AstNodeElement * root) {
        auto * parent = dynamic_cast<core::BaseNodeContext*>(block->getParent());
        if (!parent) return;

        for (auto p : block->inputProxies()) {
            if (!is_serializable_proxy_name(p->getName())) continue;
            auto * parent_proxy = parent->findExportedAsInput(p->getConnectable());
            if (!parent_proxy || !is_serializable_proxy_name(parent_proxy->getName())) continue;

            auto attr = root->getAttribute(p->getName());
            if (!attr) {
                attr = AstAttribute::create(p->getName());
                root->addAttribute(attr);
            }
            attr->setInProxyExport(parent_proxy->getName());
            attr->bind(p);
        }

        for (auto p : block->outputProxies()) {
            if (!is_serializable_proxy_name(p->getName())) continue;
            auto * parent_proxy = parent->findExportedAsOutput(p->getConnectable());
            if (!parent_proxy || !is_serializable_proxy_name(parent_proxy->getName())) continue;

            auto attr = root->getAttribute(p->getName());
            if (!attr) {
                attr = AstAttribute::create(p->getName());
                root->addAttribute(attr);
            }
            attr->setOutProxyExport(parent_proxy->getName());
            attr->bind(p);
        }
    }

    // Restore the symmetric operation.  The BlockNode already exposes its
    // internal endpoint as `p`; export the same underlying connectable through
    // the parent context.  BaseConnectable::export*ToContext walks the context
    // chain, reuses the existing BlockNode proxy and creates only the missing
    // parent proxy.
    static void load_parent_proxy_exports(core::BaseNodeContext * block, AstNodeElement * root) {
        auto * parent = dynamic_cast<core::BaseNodeContext*>(block->getParent());
        if (!parent) return;

        for (auto p : block->inputProxies()) {
            auto attr = root->getAttribute(p->getName());
            if (!attr || !attr->isInProxyExported()) continue;

            auto * parent_proxy = p->getConnectable()->exportInputToContext(
                parent, attr->getInProxyExport());

            if (!parent_proxy) {
                std::cerr << "[AST Load] Cannot re-export block input '"
                          << block->getName() << "." << p->getName()
                          << "' as parent proxy '" << attr->getInProxyExport()
                          << "'." << std::endl;
                continue;
            }

            attr->bind(p);
        }

        for (auto p : block->outputProxies()) {
            auto attr = root->getAttribute(p->getName());
            if (!attr || !attr->isOutProxyExported()) continue;

            auto * parent_proxy = p->getConnectable()->exportOutputToContext(
                parent, attr->getOutProxyExport());

            if (!parent_proxy) {
                std::cerr << "[AST Load] Cannot re-export block output '"
                          << block->getName() << "." << p->getName()
                          << "' as parent proxy '" << attr->getOutProxyExport()
                          << "'." << std::endl;
                continue;
            }

            attr->bind(p);
        }
    }


    // Only the AST knows how a runtime-defined public interface is persisted.
    // Core exposes the *origin* of each proxy, not a "saved" or "dirty" flag.
    // A generated block's children exist after its C++ constructor, so one
    // direct child name + one typed data pin name identify an export exactly.
    // Group interfaces are not limited to Data links. Task inputs and signal
    // outputs are BaseConnectable too and must survive the same save/load
    // round-trip (for example an object-owned integrator exporting
    // `integrate` and `finalize`). Direction/type validation remains owned by
    // BaseConnectable::export*ToContext and the typed proxy factories.
    static bool is_exportable_endpoint(core::BaseConnectable * endpoint) {
        return endpoint != nullptr;
    }

    // Reject ambiguous component.Data references instead of guessing an
    // endpoint or exposing a nested/foreign component accidentally.
    static core::BaseConnectable * find_direct_data(
        core::BaseNodeContext * block, const std::string & path) {
        const auto separator = path.find('.');
        if (separator == std::string::npos || separator == 0 ||
            separator + 1 == path.size() ||
            path.find('.', separator + 1) != std::string::npos)
            return nullptr;

        auto * child = block->getNode(path.substr(0, separator));
        if (!child || child->getContainerContext() != block)
            return nullptr;

        const std::string data_name = path.substr(separator + 1);
        core::BaseConnectable * result = nullptr;
        auto consider = [&](core::BaseConnectable * candidate) {
            if (!is_exportable_endpoint(candidate) || data_name != candidate->getName())
                return true;
            if (result && result != candidate)
                return false;
            result = candidate;
            return true;
        };

        // Block-like components often publish a stable public alias whose
        // underlying decorator has a different private name (for example a
        // TriangleTopology exposes its `triangles` decorator as `elmts`).
        // A Group export names the public child pin, so resolve those aliases
        // before falling back to the child's raw connectables.
        if (auto * child_context = dynamic_cast<core::BaseNodeContext*>(child)) {
            const auto consider_proxy = [&](core::BaseProxy * proxy) {
                if (!proxy || data_name != proxy->getName()) return true;
                auto * endpoint = proxy->getConnectable();
                if (!is_exportable_endpoint(endpoint)) return true;
                if (result && result != endpoint) return false;
                result = endpoint;
                return true;
            };
            for (auto * proxy : child_context->inputProxies())
                if (!consider_proxy(proxy)) return nullptr;
            for (auto * proxy : child_context->outputProxies())
                if (!consider_proxy(proxy)) return nullptr;
        }

        // A DataNode is itself a data signal, whereas ordinary child nodes
        // register named data pins in getConnectable().
        if (auto * data = dynamic_cast<core::BaseDataNode*>(child))
            if (!consider(data)) return nullptr;
        for (auto * candidate : child->getConnectable())
            if (!consider(candidate)) return nullptr;
        return result;
    }

    static std::string direct_data_path(
        core::BaseNodeContext * block, core::BaseConnectable * endpoint) {
        if (!is_exportable_endpoint(endpoint)) return {};
        for (auto * child : block->getNodes()) {
            if (child->getContainerContext() != block) continue;
            if (auto * child_context = dynamic_cast<core::BaseNodeContext*>(child)) {
                for (auto * proxy : child_context->inputProxies())
                    if (proxy->getConnectable() == endpoint)
                        return std::string(child->getName()) + "." + proxy->getName();
                for (auto * proxy : child_context->outputProxies())
                    if (proxy->getConnectable() == endpoint)
                        return std::string(child->getName()) + "." + proxy->getName();
            }
            if (dynamic_cast<core::BaseConnectable*>(child) == endpoint)
                return std::string(child->getName()) + "." + endpoint->getName();
            for (auto * candidate : child->getConnectable())
                if (candidate == endpoint)
                    return std::string(child->getName()) + "." + endpoint->getName();
        }
        return {};
    }

    // A C++-declared proxy is reconstructed by the block constructor and
    // therefore needs no export declaration in the scene. Runtime-defined
    // proxies need their definition even with zero outside connections.
    static void save_dynamic_data_exports(
        core::BaseNodeContext * block, AstNodeElement * root) {
        const auto save_one = [block, root](core::BaseProxy * proxy, bool input) {
            // Dotted internal Data *targets* are valid, but the exported
            // alias after '<' / '>' must be a single public pin identifier.
            if (!is_serializable_proxy_name(proxy->getName())) {
                std::cerr << "[AST Save] Ignoring invalid runtime data export alias '"
                          << proxy->getName() << "' in block '"
                          << block->getName() << "'." << std::endl;
                return;
            }
            const std::string path = direct_data_path(block, proxy->getConnectable());
            if (path.empty()) return; // SOFA deep paths belong to their own bindings.
            // Refuse to serialize an ambiguous or stale name that could bind a
            // different component after a save/load round trip.
            if (find_direct_data(block, path) != proxy->getConnectable()) {
                std::cerr << "[AST Save] Ambiguous runtime data export '"
                          << path << "' in block '" << block->getName() << "'." << std::endl;
                return;
            }

            auto attr = AstAttribute::create(path);
            if (input) {
                attr->setInProxyExport(proxy->getName());
                if (auto* multiplex = proxy->getMultiplex())
                    attr->setInMultiplexExport(multiplex->getName());
            } else {
                attr->setOutProxyExport(proxy->getName());
                if (auto* multiplex = proxy->getMultiplex())
                    attr->setOutMultiplexExport(multiplex->getName());
            }
            root->addAttribute(attr);
            if (auto bound = root->getAttribute(path)) bound->bind(proxy);
        };

        for (auto * proxy : block->dynamicInputProxies()) save_one(proxy, true);
        for (auto * proxy : block->dynamicOutputProxies()) save_one(proxy, false);
    }

    static bool has_conflicting_alias(core::BaseNodeContext * block,
                                      const std::string & alias,
                                      core::BaseConnectable * endpoint) {
        for (auto * proxy : block->inputProxies())
            if (proxy->getName() == alias && proxy->getConnectable() != endpoint)
                return true;
        for (auto * proxy : block->outputProxies())
            if (proxy->getName() == alias && proxy->getConnectable() != endpoint)
                return true;
        return false;
    }

    // Some public endpoints are decorators materialized only after another
    // AST connection has been restored.  Mechanical topology
    // `linear_operator` is the canonical example: connecting a
    // MechanicalObject to the topology creates the endpoint.  Proxy exports
    // participate in the same fixed-point connection pass so a GroupNode can
    // remain a real object boundary instead of leaking decorated children to
    // the parent scene.
    class DeferredDataExport final : public AstConnection {
    public:
        DeferredDataExport(core::BaseNodeContext * block,
                           std::string path,
                           AstAttribute::SPtr attribute,
                           bool input,
                           std::string alias)
            : m_block(block), m_path(std::move(path)),
              m_attribute(std::move(attribute)), m_input(input),
              m_alias(std::move(alias)) {}

        bool do_load() override {
            auto * endpoint = find_direct_data(m_block, m_path);
            if (!endpoint) {
                error() << "cannot resolve deferred block export '" << m_path
                        << "' in block '"
                        << (m_block ? m_block->getName() : "<null>") << "'";
                return false;
            }
            if (has_conflicting_alias(m_block, m_alias, endpoint)) {
                error() << "duplicate block proxy name '" << m_alias
                        << "' for deferred export '" << m_path << "'";
                return false;
            }

            auto * proxy = m_input
                ? static_cast<core::BaseProxy*>(endpoint->exportInputToContext(m_block, m_alias))
                : static_cast<core::BaseProxy*>(endpoint->exportOutputToContext(m_block, m_alias));
            if (!proxy || m_alias != proxy->getName()) {
                error() << "cannot restore deferred block export '" << m_path
                        << "' as '" << m_alias << "'";
                return false;
            }

            if (m_input && m_attribute->isInMultiplexExport()) {
                if (!addToMultiplex(static_cast<core::InputProxy*>(proxy),
                                    m_attribute->getInMultiplexExport())) {
                    error() << "cannot restore input multiplex for deferred export '"
                            << m_path << "'";
                    return false;
                }
            } else if (!m_input && m_attribute->isOutMultiplexExport()) {
                if (!addToMultiplex(static_cast<core::OutputProxy*>(proxy),
                                    m_attribute->getOutMultiplexExport())) {
                    error() << "cannot restore output multiplex for deferred export '"
                            << m_path << "'";
                    return false;
                }
            }
            m_attribute->bind(proxy);
            return true;
        }

    private:
        core::BaseNodeContext * m_block;
        std::string m_path;
        AstAttribute::SPtr m_attribute;
        bool m_input;
        std::string m_alias;
    };

    static void load_dynamic_data_exports(
        core::BaseNodeContext * block, AstNodeElement * root) {
        for (const auto & entry : root->getAttributes()) {
            const auto & path = entry.first;
            auto attr = entry.second;
            if (!attr || path.find('.') == std::string::npos ||
                (!attr->isInProxyExported() && !attr->isOutProxyExported()))
                continue;

            // A direct BlockNode export is a relative Assist path such as
            // Child.data. SOFA exports use ./Node/Object.data (or an absolute
            // path) and must be resolved by AST_SofaRoot after its embedded
            // XML hierarchy has been instantiated. Do not report these as
            // invalid Assist exports or consume their AST attributes here.
            if (path.compare(0, 2, "./") == 0 || path.front() == '/')
                continue;

            const auto restore = [&](bool input, const std::string & alias) {
                if (alias.empty()) return;
                auto * endpoint = find_direct_data(block, path);
                if (!endpoint) {
                    attr->make_connection_loading<DeferredDataExport>(
                        block, path, attr, input, alias);
                    // The attribute is valid but its endpoint is intentionally
                    // late-bound. Suppress the premature unknown-attribute
                    // diagnostic; the fixed-point loader reports a precise
                    // connection error if the endpoint never appears.
                    attr->bind(block);
                    return;
                }
                if (has_conflicting_alias(block, alias, endpoint)) {
                    std::cerr << "[AST Load] Duplicate block proxy name '" << alias
                              << "' for '" << path << "'." << std::endl;
                    return;
                }

                auto * proxy = input
                    ? static_cast<core::BaseProxy*>(endpoint->exportInputToContext(block, alias))
                    : static_cast<core::BaseProxy*>(endpoint->exportOutputToContext(block, alias));
                if (!proxy || alias != proxy->getName()) {
                    std::cerr << "[AST Load] Cannot restore block data export '"
                              << path << "' as '" << alias << "'." << std::endl;
                    return;
                }

                // Restore dynamic multiplex membership through the existing typed
                // factories; an existing C++ multiplex is reused by name.
                if (input && attr->isInMultiplexExport()) {
                    if (!addToMultiplex(static_cast<core::InputProxy*>(proxy),
                                        attr->getInMultiplexExport()))
                        std::cerr << "[AST Load] Cannot restore input multiplex for '" << path << "'.\n";
                } else if (!input && attr->isOutMultiplexExport()) {
                    if (!addToMultiplex(static_cast<core::OutputProxy*>(proxy),
                                        attr->getOutMultiplexExport()))
                        std::cerr << "[AST Load] Cannot restore output multiplex for '" << path << "'.\n";
                }

                // The AST has been consumed: BaseNode's unknown-attribute
                // diagnostic should not treat this export as a C++ parameter.
                attr->bind(proxy);
            };

            if (attr->isInProxyExported())
                restore(true, attr->getInProxyExport());
            if (attr->isOutProxyExported())
                restore(false, attr->getOutProxyExport());
        }
    }

    static bool save(core::BlockNode * group, AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        AST_BaseNode::save(group,root);

        for (auto p:group->inputProxies()) write_proxy_connection(group,root,p);
        for (auto p:group->outputProxies()) write_proxy_connection(group,root,p);
        for (auto m:group->inputLinkMultiplex()) write_mplex_connection(group,root,m);
        for (auto m:group->inputSignalMultiplex()) write_mplex_connection(group,root,m);
        for (auto m:group->outputLinkMultiplex()) write_mplex_connection(group,root,m);
        for (auto m:group->outputSignalMultiplex()) write_mplex_connection(group,root,m);

        save_dynamic_data_exports(group, root);

        // A BlockNode pin can itself be exported by its parent GroupNode.
        // Save that second proxy boundary after the regular proxy connections;
        // AstParamContainer::addAttribute merges both pieces on the same pin.
        save_parent_proxy_exports(group,root);

        // Unlike a GroupNode, a BlockNode can mix constructor-owned children
        // with runtime components. Persist only the latter: constructor-owned
        // solver tasks and relays are recreated by C++ and must never duplicate
        // after a load/save round trip.
        auto section = AstSectionElement::create();
        bool hasRuntimeChildren = false;
        for (auto n : group->getDynamicNodes()) {
            auto node = AstNodeElement::create(n->getClassName());
            if (AstSaveFactory::invoke(n,node.get())) {
                section->addChild(node);
                node->bind(n);
                hasRuntimeChildren = true;
            }
        }
        if (hasRuntimeChildren) {
            section->bind(group);
            root->addSection(section);
        }

        root->bind(group);

        return true;
    }

    static bool load(core::BaseNodeContext * block, AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        // Constructor-owned children already exist. Runtime children from the
        // bracket section are created contextually before links are restored.
        for (auto s : root->getSections())
            load_section(block,s.get());

        // Restore the public interface before external connections and
        // parent-group reexports.
        load_dynamic_data_exports(block,root);
        load_parent_proxy_exports(block,root);

        load_proxy_connections(block,root);

        AST_BaseNode::load(block,elmt);

        root->bind(block);

        for (auto attr : root->getAttributes()) {
            if (! attr.second->getBind())
                std::cerr << "[AST Load] Block '" << block->getName() << "' ("
                          << root->getClassName() << ") has no attribute named '" << attr.first << "'." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BlockNode>(&load);
        AstSaveFactory::add<core::BlockNode>(&save);
    
        return true;
    }();
}

}
