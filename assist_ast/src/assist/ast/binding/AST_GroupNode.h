#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/GroupNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>

namespace assist::ast {

namespace AST_GroupNode {

static bool save(core::GroupNode * group, AstElement * elmt) {
    AstContextElement * root = elmt->as<AstContextElement>();
    if (!root) return false;

    AST_ParamsContainer::save(group,root);

    for (auto n : group->getNodes()) {
        if (dynamic_cast<core::BaseDataNode*>(n)) {
            auto datanode = AstNodeElement::create(n->getClassName(),
                                                   n->getTemplateName(),
                                                   n->getNamespaceName());

            if (AstSaveFactory::invoke(n,datanode.get())) {
                root->addData(datanode);
                datanode->bind(n);
            }
        } else if (dynamic_cast<core::BaseNodeContext*>(n)) {
            auto node = AstContextElement::create(n->getClassName(),
                                                  n->getTemplateName(),
                                                  n->getNamespaceName());

            if (AstSaveFactory::invoke(n,node.get())) {
                root->addContext(node);
                node->bind(n);
            }
        } else {
            auto node = AstNodeElement::create(n->getClassName(),
                                               n->getTemplateName(),
                                               n->getNamespaceName());

            if (AstSaveFactory::invoke(n,node.get())) {
                root->addNode(node);
                node->bind(n);
            }
        }
    }

    for (auto p:group->inputProxies()) AST_Context::write_proxy_connection(group,parent,p);
    for (auto p:group->outputProxies()) AST_Context::write_proxy_connection(group,parent,p);
    for (auto m:group->inputLinkMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
    for (auto m:group->inputSignalMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
    for (auto m:group->outputLinkMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
    for (auto m:group->outputSignalMultiplex()) AST_Context::write_mplex_connection(group,parent,m);

    root->bind(group);
    return true;
}

static bool load(core::GroupNode * group, AstElement * elmt) {
    AstContextElement * root = elmt->as<AstContextElement>();
    if (!root) return false;

    for (auto e : root->getData()) AST_Context::load_internal(group,e.get());
    for (auto e : root->getNodes()) AST_Context::load_internal(group,e.get());
    for (auto e : root->getContext()) AST_Context::load_internal(group,e.get());

    //Here we need to read exports (proxy and multiplex)
    for (auto p : group->inputProxies()) {
        if (!p->isMultiplex()) AST_Context::read_connection_attribute(group->getParent(), p, parent->getRoot(), parent->Attribute(p->getName()));
        else AST_Context::read_connection_attribute(group->getParent(), p, parent->getRoot(), parent->Attribute(p->getMultiplex()->getName()));
    }

    for (auto p : group->outputProxies()) {
        if (!p->isMultiplex()) AST_Context::read_connection_attribute(group->getParent(), p, parent->getRoot(), parent->Attribute(p->getName()));
        else AST_Context::read_connection_attribute(group->getParent(), p, parent->getRoot(), parent->Attribute(p->getMultiplex()->getName()));
    }

    //Read params at end
    AST_ParamsContainer::load(group,root);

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
