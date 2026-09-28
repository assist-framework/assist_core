#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>
#include <assist/ast/binding/AST_BaseNode.h>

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
    static void save_parent_proxy_exports(core::BlockNode * block, AstNodeElement * root) {
        auto * parent = dynamic_cast<core::BaseNodeContext*>(block->getParent());
        if (!parent) return;

        for (auto p : block->inputProxies()) {
            auto * parent_proxy = parent->findExportedAsInput(p->getConnectable());
            if (!parent_proxy) continue;

            auto attr = root->getAttribute(p->getName());
            if (!attr) {
                attr = AstAttribute::create(p->getName());
                root->addAttribute(attr);
            }
            attr->setInProxyExport(parent_proxy->getName());
            attr->bind(p);
        }

        for (auto p : block->outputProxies()) {
            auto * parent_proxy = parent->findExportedAsOutput(p->getConnectable());
            if (!parent_proxy) continue;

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
    static void load_parent_proxy_exports(core::BlockNode * block, AstNodeElement * root) {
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

        // A BlockNode pin can itself be exported by its parent GroupNode.
        // Save that second proxy boundary after the regular proxy connections;
        // AstParamContainer::addAttribute merges both pieces on the same pin.
        save_parent_proxy_exports(group,root);

        root->bind(group);

        return true;
    }

    static bool load(core::BlockNode * block, AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        // Restore re-exports first so attributes such as `.elmts > points`
        // are recognized as BlockNode public pins rather than reported as
        // unknown component attributes.
        load_parent_proxy_exports(block,root);

        AST_BaseNode::load(block,elmt);

        load_proxy_connections(block,root);

        root->bind(block);

        for (auto attr : root->getAttributes()) {
            if (! attr.second->getBind())
                std::cerr << "[AST Load] Block '" << block->getName() << "' ("
                          << root->getClassName() << ") has no attribute named '" << attr.first << "'." << std::endl;
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BlockNode>(&load);
        AstSaveFactory::add<core::BlockNode>(&save);
    }
}

}
