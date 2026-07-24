#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>

namespace assist::ast {

namespace AST_GroupNode {

static bool save(core::GroupNode * group, AstElement * elmt) {
    AstNodeElement * root = elmt->as<AstNodeElement>();
    if (!root) return false;

    AST_ParamsContainer::save(group,root);

    for (auto p:group->inputProxies()) write_proxy_connection(group,root,p);
    for (auto p:group->outputProxies()) write_proxy_connection(group,root,p);
    for (auto m:group->inputLinkMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->inputSignalMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->outputLinkMultiplex()) write_mplex_connection(group,root,m);
    for (auto m:group->outputSignalMultiplex()) write_mplex_connection(group,root,m);

    auto section = AstSectionElement::create();
    root->addChild(section);

    for (auto n : group->getNodes()) {
        auto node = AstNodeElement::create(n->getClassName(),
                                           n->getTemplateName(),
                                           n->getNamespaceName());

        if (AstSaveFactory::invoke(n,node.get())) {
            section->addChild(node);
            node->bind(n);
        }
    }

    root->bind(group);
    return true;
}


static bool load(core::GroupNode * group, AstElement * elmt) {
    AstNodeElement * root = elmt->as<AstNodeElement>();
    if (!root) return false;

    for (auto e : root->getChilds()) {
        if (auto section = std::dynamic_pointer_cast<AstSectionElement>(e)) load_section(group,section.get());
        else if (auto node = std::dynamic_pointer_cast<AstNodeElement>(e)) load_node(group,node.get());
    }

    load_proxy_connections(group,root);

    //Read params at end
    AST_ParamsContainer::load(group,root);

    for (auto attr : root->getAttributes()) {
        if (! attr.second->getBind())
            std::cerr << "[AST] " << root->getClassName() << " has no attribute " << attr.first << " cannot load attribute in node " << group->getName() << std::endl;
    }

    root->bind(group);
    return true;
}

static void initPlugin(void) __attribute__((constructor));
static void initPlugin(void) {
    AstLoadFactory::add<core::GroupNode>(&load);
    AstSaveFactory::add<core::GroupNode>(&save);
}

}

}
