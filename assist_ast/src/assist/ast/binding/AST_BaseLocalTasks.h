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


namespace AST_TaskInput_BaseConnectable {

    bool save(core::TaskInput_BaseConnectable* c, AstElement * elmt) {

        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());

        std::unordered_set<core::BaseConnectable*> connected;
        for (auto it = c->getConnectectedSignals().cbegin();it!=c->getConnectectedSignals().cend();it++) {
            if (auto owner = dynamic_cast<core::BaseConnectable*>((*it)->getOwner())) {
                connected.insert(owner);
            }
        }

        if (save_proxies(c,attr) || save_connections(c,attr,connected)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    bool load(core::TaskInput_BaseConnectable * c, AstElement * elmt) {

        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) || load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Task input '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

//        auto attr = component->Attribute(c->getName());
//        if (! attr) return true;

//        std::string value = attr->get();

//        auto tokens = read_links(c,c->getConnectableOwner()->getContainerContext(),component->getRoot(),BaseConnectionLoading::splitLinks(value));
//        if (auto ctx = dynamic_cast<core::BaseNodeContext*>(c->getConnectableOwner()->getContainerContext()))
//            tokens = export_connectable(c,ctx,tokens);

//        if (! tokens.empty()) {
//            std::cerr << "[AST] " << c->getName() << " cannot read attribute " << attr->Value() << " tokens : " << std::endl;
//            for (auto t : tokens) std::cerr << " " << t << std::endl;
//        }

//        attr->bind(c);
        return true;
    }

    bool isConnected(core::TaskInput_BaseConnectable * link,core::BaseDataSignal * node) {
        const auto & c = link->getConnectectedSignals();
        // if (c.find(&node->signal_modification) != c.cend()) return true;
        // if (c.find(&node->signal_validation) != c.cend()) return true;
        // if (c.find(&node->signal_invalidation) != c.cend()) return true;
        for (core::BaseInternalSignal * s : node->getSignals()) {
            if (c.find(s) != c.cend()) return true;
        }
        return false;
    }

    bool isConnected(core::TaskInput_BaseConnectable * link,core::BaseSignalOut* signal) {
        auto & c = link->getConnectectedSignals();
        if (c.find(signal->getSignal()) != c.cend()) return true;
        return false;
    }

    static bool connect_signal(core::TaskInput_BaseConnectable * link, core::BaseConnectable * c, std::stringstream  & error) {
        if (auto * node = dynamic_cast<core::BaseDataSignal*>(c)) {
            node->connect(link);//->connect(&node->signal_modification);
            if (isConnected(link,node)) return true;

            error << "Cannot connect task input '" << link->getConnectableOwner()->getName() << "::" << link->getName() << "' with data '" <<  node->getConnectableOwner()->getName() << "::" << node->getName() << "'";
        } else if (auto * pin = dynamic_cast<core::BaseSignalOut*>(c)) {
            pin->connect(link);
            if (isConnected(link,pin)) return true;

            error << "Cannot connect task input '" << link->getConnectableOwner()->getName() << "::" << link->getName() << "' with signal '" << pin->getConnectableOwner()->getName() << "::" << pin->getName() << "'";
        } else {
            error << link->getName() << " core::TaskInput_BaseConnectable can only be connected to BaseDataSignal or BaseSignalOut. Provided link to : " << core::helper::NameDecoder::decodeClassName(typeid(*c)) << " " << c->getName();
        }

        return false;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::TaskInput_BaseConnectable>(&load);
        AstSaveFactory::add<core::TaskInput_BaseConnectable>(&save);
        AstConnectFactory::add<core::TaskInput_BaseConnectable>(&connect_signal);
    }
}

}
