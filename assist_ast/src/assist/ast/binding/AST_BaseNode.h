#pragma once

#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/nodes/BlockNode.h>
#include <assist/ast/AstFactory.h>
#include <iostream>
#include <assist/core/ObjectFactory.h>
#include <assist/core/type/vector.h>
#include <assist/core/model/Context.h>
#include <assist/ast/binding/AST_BaseLocalTasks.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_BaseNode {

    static std::map<std::string,std::set<std::string> > get_avail_template_namespace(const std::string & classname) {
        std::map<std::string,std::set<std::string> > res;
        for (auto it=core::ObjectFactoryBase::getFactories().cbegin();it!=core::ObjectFactoryBase::getFactories().cend();it++) {
            for (auto entry : it->second->entries()) {
                if (classname == entry->getClassName()) {
                    res[entry->getTemplateName()].insert(entry->getNamespaceName());
                }
            }
        }
        return res;
    }

    static void save_namespace(core::BaseNode * node, AstNodeElement * ast,const std::set<std::string> & avail_namespace) {
        if (avail_namespace.size() == 1) {
            auto namespace_fac = *avail_namespace.cbegin();

            if (node->getNamespaceName() != namespace_fac) {                
                std::cerr << "[AST Save] Component '" << node->getClassName()
                          << "' uses namespace '" << node->getNamespaceName()
                          << "', but the factory only registers namespace '" << namespace_fac << "'." << std::endl;

                auto attr_namespace = AstAttribute::create("namespace");
                attr_namespace->setValue(node->getNamespaceName());
                ast->addAttribute(attr_namespace);
                attr_namespace->bind(node);
            } //else no need to save namespace
        } else {
            auto it = avail_namespace.find(node->getNamespaceName());

            if (it==avail_namespace.cend()) {
                std::cerr << "[AST Save] Namespace '" << node->getNamespaceName()
                          << "' is not registered for component '" << node->getClassName() << "'." << std::endl;
            }

            auto attr_namespace = AstAttribute::create("namespace");
            attr_namespace->setValue(node->getNamespaceName());
            ast->addAttribute(attr_namespace);
            attr_namespace->bind(node);
        }
    }

    static void save_template_namespace(core::BaseNode * node, AstNodeElement * ast) {
        auto avail_templates_namespace = get_avail_template_namespace(node->getClassName());

        if (avail_templates_namespace.size() == 1) {
            auto template_fac = avail_templates_namespace.cbegin()->first;

            if (node->getTemplateName() != template_fac) {
                std::cerr << "[AST Save] Component '" << node->getClassName()
                          << "' uses template '" << node->getTemplateName()
                          << "', but the factory only registers template '" << template_fac << "'." << std::endl;

                auto attr_template = AstAttribute::create("template");
                attr_template->setValue(node->getTemplateName());
                ast->addAttribute(attr_template);
                attr_template->bind(node);

                auto attr_namespace = AstAttribute::create("namespace");
                attr_namespace->setValue(node->getNamespaceName());
                ast->addAttribute(attr_namespace);
                attr_namespace->bind(node);
            } else {
                //no need to save template
                save_namespace(node,ast,avail_templates_namespace.cbegin()->second);
            }
        } else {
            auto it = avail_templates_namespace.find(node->getTemplateName());

            auto attr_template = AstAttribute::create("template");
            attr_template->setValue(node->getTemplateName());
            ast->addAttribute(attr_template);
            attr_template->bind(node);

            if (it==avail_templates_namespace.cend()) {
                std::cerr << "[AST Save] Template '" << node->getTemplateName()
                          << "' is not registered for component '" << node->getClassName() << "'." << std::endl;

                auto attr_namespace = AstAttribute::create("namespace");
                attr_namespace->setValue(node->getNamespaceName());
                ast->addAttribute(attr_namespace);
                attr_namespace->bind(node);
            } else {
                save_namespace(node,ast,it->second);
            }
        }
    }

    static bool save(core::BaseNode * node, AstElement * elmt) {
        AstNodeElement * ast = elmt->as<AstNodeElement>();
        if (!ast) return false;

        save_template_namespace(node,ast);

        if (auto pc = dynamic_cast<core::ParamsContainer*>(node)) {
            AST_ParamsContainer::save(pc,ast);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(node)) {
            AST_BaseLinkContainer::save(lc,ast);
        }

        if (auto tc = dynamic_cast<core::TaskContainer*>(node)) {
            AST_TaskContainer::save(tc,ast);
        }

        if (auto tc = dynamic_cast<core::BaseInterfaceContainer*>(node)) {
            AstSaveFactory::invoke(tc->getDataInterface(),elmt);
        }

        ast->bind(node);
        return true;
    }


    static bool load(core::BaseNode * node, AstElement * elmt) {
        AstNodeElement * ast = elmt->as<AstNodeElement>();
        if (!ast) return false;

        if (auto pc = dynamic_cast<core::ParamsContainer*>(node)) {
            AST_ParamsContainer::load(pc,elmt);
        }

        if (auto lc = dynamic_cast<core::BaseLinkContainer*>(node)) {
            AST_BaseLinkContainer::load(lc,elmt);
        }

        if (auto tc = dynamic_cast<core::TaskContainer*>(node)) {
            AST_TaskContainer::load(tc,elmt);
        }

        if (auto tc = dynamic_cast<core::BaseInterfaceContainer*>(node)) {
            AstLoadFactory::invoke(tc->getDataInterface(),elmt);
        }

        for (auto attr : ast->getAttributes()) {
            // RobotDrawer creates these calculated outputs only after its mesh
            // input validates. Historical XML serialized their values before
            // that point; the current component must recompute them instead.
            const bool serialized_robot_drawer_output =
                node->getClassName() == "RobotDrawer" &&
                attr.first.size() == 4 &&
                (attr.first.rfind("pos", 0) == 0 || attr.first.rfind("tri", 0) == 0) &&
                attr.first[3] >= '0' && attr.first[3] <= '9';
            if (serialized_robot_drawer_output) {
                attr.second->bind(node);
                continue;
            }
            if (! attr.second->getBind())
                std::cerr << "[AST Load] Component '" << node->getName() << "' ("
                          << node->getClassName() << ") has no attribute named '" << attr.first << "'." << std::endl;
        }

        ast->bind(node);
        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseNode>(&load);
        AstSaveFactory::add<core::BaseNode>(&save);
    
        return true;
    }();
}




//namespace AST_TaskNode {

//   static bool save(core::TaskNode * node, AstElement * parent) {
//       AST_BaseNode::save(node,parent);
//       for (unsigned i=0;i<node->getTasks().size();i++) {
//           AST_BaseLocalTask::save(node->getTasks()[i],parent);
//       }
//       return true;
//   }

//   static bool load(core::TaskNode * node, AstElement * parent) {
//       AST_BaseNode::load(node,parent);

////       for (unsigned i=0;i<node->getTasks().size();i++) {
////           AST_BaseLocalTask::load(node->getTasks()[i],parent);
////       }
//       return true;
//   }

//   static void initPlugin(void) __attribute__((constructor));
//   static void initPlugin(void) {
//       AstLoadFactory::add<core::TaskNode>(&load);
//       AstSaveFactory::add<core::TaskNode>(&save);
//   }
//}


namespace AST_SimpleTaskNode {

    bool save(core::SimpleTaskNode* c, AstElement * component) {
        return AST_BaseNode::save(c,component);
    }

    bool load(core::SimpleTaskNode * c, AstElement * component) {
        return AST_BaseNode::load(c,component);
    }

   inline const bool initPlugin = []() {
       AstLoadFactory::add<core::SimpleTaskNode>(&load);
       AstSaveFactory::add<core::SimpleTaskNode>(&save);
   
       return true;
   }();

}

}
