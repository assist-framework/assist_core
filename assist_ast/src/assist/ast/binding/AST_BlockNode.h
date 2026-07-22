#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>
#include <assist/ast/binding/AST_BaseNode.h>

namespace assist::ast {

namespace AST_BlockNode {

    static bool save(core::BlockNode * group, AstElement * parent) {
        // AST_ParamsContainer::save(group,parent);

        AST_BaseNode::save(group,parent);

        for (auto p:group->inputProxies()) AST_Context::write_proxy_connection(group,parent,p);
        for (auto p:group->outputProxies()) AST_Context::write_proxy_connection(group,parent,p);
        for (auto m:group->inputLinkMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
        for (auto m:group->inputSignalMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
        for (auto m:group->outputLinkMultiplex()) AST_Context::write_mplex_connection(group,parent,m);
        for (auto m:group->outputSignalMultiplex()) AST_Context::write_mplex_connection(group,parent,m);

        parent->bind(group);
        return true;
    }


    static bool load(core::BlockNode * group, AstElement * parent) {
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
        // AST_ParamsContainer::load(group,parent);

        AST_BaseNode::load(group,parent);

        parent->bind(group);
        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BlockNode>(&load);
        AstSaveFactory::add<core::BlockNode>(&save);
    }
}

}
