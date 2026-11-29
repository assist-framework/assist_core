#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>
#include <assist/ast/binding/AST_BlockNode.h>

namespace assist::ast {

namespace AST_GroupNode {

static bool save(core::GroupNode * group, AstElement * elmt) {
    auto root = elmt->as<AstNodeElement>();
    if (!root) return false;

    AST_ParamsContainer::save(group,root);

    for (auto p:group->inputProxies()) write_proxy_connection(group,root,p);
    for (auto p:group->outputProxies()) write_proxy_connection(group,root,p);
    for (auto m:group->inputLinkMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->inputSignalMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->outputLinkMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->outputSignalMultiplex()) write_mplex_connection(group,root,m);

    // Runtime/context-created data exports belong to the Group interface,
    // even before the first external cable is connected.
    AST_BlockNode::save_dynamic_data_exports(group, root);
    AST_BlockNode::save_parent_proxy_exports(group, root);

    auto section = AstSectionElement::create();
    section->bind(group);
    root->addSection(section);

    for (auto n : group->getDynamicNodes()) {
        auto node = AstNodeElement::create(n->getClassName());

        if (AstSaveFactory::invoke(n,node.get())) {
            section->addChild(node);
            node->bind(n);
        }
    }

    root->bind(group);
    return true;
}


static bool load(core::GroupNode * group, AstElement * elmt) {
    auto root = elmt->as<AstNodeElement>();
    if (!root) return false;

    for (auto s : root->getSections()) {
        load_section(group,s.get());
    }

    // Child nodes must exist before resolving dynamic Child.data exports.
    AST_BlockNode::load_dynamic_data_exports(group, root);
    AST_BlockNode::load_parent_proxy_exports(group, root);
    load_proxy_connections(group,root);

    //Read params at end
    AST_ParamsContainer::load(group,root);

    for (auto attr : root->getAttributes()) {
        if (! attr.second->getBind())
            std::cerr << "[AST Load] Group '" << group->getName() << "' ("
                      << root->getClassName() << ") has no attribute named '" << attr.first << "'." << std::endl;
    }

    root->bind(group);
    return true;
}

inline const bool initPlugin = []() {
    AstLoadFactory::add<core::GroupNode>(&load);
    AstSaveFactory::add<core::GroupNode>(&save);

    return true;
}();

}

}
