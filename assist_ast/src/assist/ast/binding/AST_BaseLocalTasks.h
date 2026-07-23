#pragma once

#include <assist/core/model/Base.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/tasks/TaskInputs.h>
#include <assist/core/model/tasks/TaskRequirements.h>
#include <assist/core/model/nodes/SimpleTaskNode.h>
#include <assist/ast/binding/AST_BaseNode.h>
#include <assist/ast/binding/AST_BaseParams.h>
#include <assist/ast/binding/AST_BaseConnectable.h>

namespace assist::ast {

namespace AST_BaseTaskRequirement {

    //default nothing to do...
    static bool save(core::BaseTaskRequirement * /*c*/, AstElement * ) { return true; }
    static bool load(core::BaseTaskRequirement * /*c*/, AstElement * ) { return true; }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseTaskRequirement>(&load);
        AstSaveFactory::add<core::BaseTaskRequirement>(&save);
    }
}



namespace AST_BaseTaskInput {

    //default nothing to do
    static bool save(core::BaseTaskInput* /*c*/, AstElement * ) { return true; }
    static bool load(core::BaseTaskInput * , AstElement * ) { return true; }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseTaskInput>(&load);
        AstSaveFactory::add<core::BaseTaskInput>(&save);
    }
}

namespace AST_BaseLocalTask {

   bool save(core::BaseLocalTask* c, AstElement * component) {
       // if (auto n = dynamic_cast<core::SimpleTaskNode*>(c)) {
       //     AST_BaseNode::save(c,component);
       //     return;
       // }

       for (unsigned i=0;i<c->get_requirements().size();i++) {
           AstSaveFactory::invoke(c->get_requirements()[i],component);
       }

       for (auto in : c->get_inputs()) {
           AstSaveFactory::invoke(in,component);
       }

       return true;
   }

   bool load(core::BaseLocalTask * c, AstElement * component) {
       // for (unsigned i=0;i<c->get_requirements().size();i++) {
       //     AstLoadFactory::invoke(c->get_requirements()[i],component);
       // }

       for (auto in : c->get_inputs()) {
           AstLoadFactory::invoke(in,component);
       }

       return true;
   }

   // static void initPlugin(void) __attribute__((constructor));
   // static void initPlugin(void) {
   //     AstLoadFactory::add<core::BaseLocalTask>(&load);
   //     AstSaveFactory::add<core::BaseLocalTask>(&save);
   // }
}

}

