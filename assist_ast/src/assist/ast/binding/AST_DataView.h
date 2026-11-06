#pragma once

#include <assist/core/model/nodes/DataView.h>
#include <assist/core/model/links/Params.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/ast/binding/AST_Utils.h>

namespace assist::ast::AST_DataView {

// A user-created projection uses the existing, deferred AST path grammar:
//
//    inspected : DataView
//        .source ~ solver.matrix
//
// Although the spelling is shared with link paths, the underlying relation
// is NOT a graph Link. DataView::connectedTo() never returns its source.
static bool save(core::DataView* view, AstElement* element) {
    if (!view || !view->isPersistent()) return false;
    auto* ast = element->as<AstNodeElement>();
    if (!ast) return false;

    AST_BaseNode::save(view, ast);

    auto* source = view->source();
    auto* signal = dynamic_cast<core::BaseConnectable*>(source);
    if (!signal) {
        if (auto* param = dynamic_cast<core::BaseParams*>(source))
            signal = param->toConnectable();
    }

    if (signal) {
        auto attr = AstAttribute::create("source");
        if (save_link(attr, view->getContainerContext(), signal)) {
            ast->addAttribute(attr);
            attr->bind(view);
        } else {
            std::cerr << "[DataView] Cannot serialize the source of '"
                      << view->getName() << "' in its current graph context."
                      << std::endl;
        }
    } else if (!view->sourcePathNode().empty()) {
        auto attr = AstAttribute::create("source");
        attr->addConnectionPath({view->sourcePathNode(),
                                 view->sourcePathAttribute()});
        ast->addAttribute(attr);
        attr->bind(view);
    }
    ast->bind(view);
    return true;
}

static bool load(core::DataView* view, AstElement* element) {
    if (!view) return false;
    auto* ast = element->as<AstNodeElement>();
    if (!ast) return false;

    // Loading from TS is an explicit user-persisted declaration.
    view->setPersistent(true);
    auto attr = ast->getAttribute("source");
    if (attr && attr->getConnectionPaths().size() > 1) {
        // A DataView is exactly one source, never a multiplexer.
        attr->bind(view);
        std::cerr << "[DataView] More than one source specified for '"
                  << view->getName() << "'." << std::endl;
    } else if (attr && !attr->getConnectionPaths().empty()) {
        // Defer resolution until *all* nodes in the scene have been loaded.
        // Retain the path even when the other node is currently unavailable.
        const auto& path = attr->getConnectionPaths().front();
        view->rememberSourcePath(path.path_node, path.node_attribute);
        load_connections(view, view->getContainerContext(), attr);
    } else if (attr) {
        attr->bind(view);
        std::cerr << "[DataView] Source must be a TS path (.source ~ node.data) for '"
                  << view->getName() << "'." << std::endl;
    }
    AST_BaseNode::load(view, ast);
    ast->bind(view);
    return true;
}

static bool connect(core::DataView* view, core::BaseConnectable* endpoint,
                    std::stringstream& error) {
    // TS paths across a folded GroupNode/BlockNode resolve via public
    // exports. Follow that presentation boundary to the real data owner;
    // the view must not alias a short-lived proxy nor create a graph Link.
    for (unsigned depth = 0; depth < 32; ++depth) {
        auto* proxy = dynamic_cast<core::BaseProxy*>(endpoint);
        if (!proxy) break;
        auto* target = proxy->getConnectable();
        if (!target || target == endpoint) break;
        endpoint = target;
    }
    auto* data = dynamic_cast<core::BaseData*>(endpoint);
    if (auto* proxy = dynamic_cast<core::BaseConnectableParam*>(endpoint))
        data = proxy->owningData();

    if (data && view->bind(data)) return true;

    error << "DataView '" << view->getName()
          << "' cannot bind its source: endpoint is not lifetime-observed Data.";
    return false;
}

inline const bool initPlugin = [] {
    AstSaveFactory::add<core::DataView>(&save);
    AstLoadFactory::add<core::DataView>(&load);
    AstConnectFactory::add<core::DataView>(&connect);
    return true;
}();

} // namespace assist::ast::AST_DataView
