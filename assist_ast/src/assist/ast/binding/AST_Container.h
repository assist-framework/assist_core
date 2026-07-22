#pragma once

#include <assist/core/model/links/Params.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

namespace AST_ParamsContainer {

    bool save(core::ParamsContainer * c, AstElement * elmt) {
        for (auto p : c->getParams())
            AstSaveFactory::invoke(p,elmt);

        return true;
    }

    bool load(core::ParamsContainer * container, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) {
            std::cerr << "[AST] provided element is not a AstParamContainer. Provided type is " << elmt->getTypeInfo() << std::endl;
            return false;
        }

        for (auto it : pc->getAttributes()) {
            if (auto res = container->getParam(it.first)) {
                AstLoadFactory::invoke(res,pc);
            }
        }
        return true;
    }

   static void initPlugin(void) __attribute__((constructor));
   static void initPlugin(void) {
       AstLoadFactory::add<core::ParamsContainer>(&load);
       AstSaveFactory::add<core::ParamsContainer>(&save);
   }

}


namespace AST_BaseLinkContainer {

    bool save(core::BaseLinkContainer * l, AstElement * data) {
        for (unsigned i=0;i<l->getInputLinks().size();i++) AstSaveFactory::invoke(l->getInputLinks()[i],data);
        for (unsigned i=0;i<l->getOutputLinks().size();i++) AstSaveFactory::invoke(l->getOutputLinks()[i],data);
        for (unsigned i=0;i<l->getInOutputLinks().size();i++) AstSaveFactory::invoke(l->getInOutputLinks()[i],data);
        for (unsigned i=0;i<l->getListInputs().size();i++) AstSaveFactory::invoke(l->getListInputs()[i],data);
        for (unsigned i=0;i<l->getListOutputs().size();i++) AstSaveFactory::invoke(l->getListOutputs()[i],data);
        for (unsigned i=0;i<l->getDataIn().size();i++) AstSaveFactory::invoke(l->getDataIn()[i],data);
        for (unsigned i=0;i<l->getDataOut().size();i++) AstSaveFactory::invoke(l->getDataOut()[i],data);
//        for (unsigned i=0;i<l->getOutputSignals().size();i++) AstSaveFactory::invoke(l->getOutputSignals()[i],data);

        return true;
    }

    bool load(core::BaseLinkContainer * link, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) {
            std::cerr << "[AST] provided element is not a AstParamContainer. Provided type is " << elmt->getTypeInfo() << std::endl;
            return false;
        }

        for (auto it : pc->getAttributes()) {
            if(auto res = link->getLink(it.first)) {
                AstLoadFactory::invoke(res,pc);
            } else if (auto res = link->findDataOut(it.first)) {
                AstLoadFactory::invoke(res,pc);
//            } else if (auto res = link->getOutputSignal(it->first)) {
//                AstLoadFactory::invoke(res,parent);
//                it = parent->delAttribute(it);
            } else if (auto res = link->findDataIn(it.first)) {
                AstLoadFactory::invoke(res,pc);
                //            } else if (auto res = link->getOutputSignal(it->first)) {
                //                AstLoadFactory::invoke(res,parent);
                //                it = parent->delAttribute(it);
            }
        }

        return true;
    }

//    static void initPlugin(void) __attribute__((constructor));
//    static void initPlugin(void) {
//        AstFactory::add<core::BaseLinkContainer>(&save,&load);
//    }
}


namespace AST_TaskContainer {

    bool save(core::TaskContainer * node, AstElement * parent) {
        for (unsigned i=0;i<node->getTasks().size();i++) {
            auto task = node->getTasks()[i];


            // for (unsigned j=0;j<task->get_requirements().size();j++) {
            //     AstSaveFactory::invoke(task->get_requirements()[j],parent);
            // }

            for (auto in : task->get_inputs()) {
                AstSaveFactory::invoke(in,parent);
            }

            for (auto out : task->getOutputSignals()) {
                AstSaveFactory::invoke(out,parent);
            }
        }
        return true;
    }

    bool load(core::TaskContainer * node, AstElement * parent) {
        for (unsigned i=0;i<node->getTasks().size();i++) {
            auto task = node->getTasks()[i];
            // for (unsigned j=0;j<task->get_requirements().size();j++) {
            //     if (! AstLoadFactory::invoke(task->get_requirements()[j],parent)) return false;
            // }

            for (auto in : task->get_inputs()) {
                if (! AstLoadFactory::invoke(in,parent)) return false;
            }

            for (auto out : task->getOutputSignals()) {
                if (! AstLoadFactory::invoke(out,parent)) return false;
            }
        }
        return true;
    }

}

}

