#pragma once

#include <assist/ast/AstFactory.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/binding/AST_Context.h>
#include <assist/ast/binding/AST_Container.h>
#include <assist/ast/binding/AST_BaseConnectable.h>
#include <assist/ast/binding/AST_BaseNode.h>

namespace assist::ast {

namespace AST_BlockNode {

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

        root->bind(group);

        return true;
    }

    static bool load(core::BlockNode * block, AstElement * elmt) {
        AstNodeElement * root = elmt->as<AstNodeElement>();
        if (!root) return false;

        //lod node export proxies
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
