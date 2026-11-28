#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/ProxyLink.h>
#include <assist/ast/AstFactory.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/ast/binding/AST_BaseParams.h>
#include <assist/ast/binding/AST_Utils.h>
#include <assist/core/model/tasks/TaskInputs.h>

namespace assist::ast {

namespace AST_BaseDataLinkIn {

    static bool save(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) || save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkIn* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) || load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Data input '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataLinkIn>(&load);
        AstSaveFactory::add<core::BaseDataLinkIn>(&save);
        AstConnectFactory::add<core::BaseDataLinkIn>(&connect_link<core::BaseDataLinkIn>);
    
        return true;
    }();

}

namespace AST_BaseDataLinkOut {

    static bool save(core::BaseDataLinkOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) || save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        if (load_proxies(c,attr) || load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Data output '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataLinkOut>(&load);
        AstSaveFactory::add<core::BaseDataLinkOut>(&save);
        AstConnectFactory::add<core::BaseDataLinkOut>(&connect_link<core::BaseDataLinkOut>);
    
        return true;
    }();

}

namespace AST_BaseDataLinkInOut {

    static bool save(core::BaseDataLinkInOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        // Save all three aspects even when the local fallback has a
        // serializable value: short-circuiting here dropped source links.
        bool saved = false;
        saved |= save_value(c,attr);
        saved |= save_proxies(c,attr);
        saved |= save_connections(c,attr);
        if (saved) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataLinkInOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        // Restore the fallback first, then enqueue the external source
        // for the deferred post-node AST connection phase.
        bool loaded = false;
        loaded |= load_value(c,attr);
        loaded |= load_proxies(c,attr);
        loaded |= load_connections(c,attr);
        if (loaded) attr->bind(c);

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataLinkInOut>(&load);
        AstSaveFactory::add<core::BaseDataLinkInOut>(&save);
        AstConnectFactory::add<core::BaseDataLinkInOut>(&connect_link<core::BaseDataLinkInOut>);
    
        return true;
    }();

}

namespace AST_BaseSignalOut {

    static bool save(core::BaseSignalOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr)) {
            attr->bind(c);
            pc->addAttribute(attr);
        }

        return true;
    }

    static bool load(core::BaseSignalOut* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;
        if (load_proxies(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Signal output '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        bool sameNamedInput = false;
        if (auto* owner = dynamic_cast<core::BaseNode*>(c->getConnectableOwner())) {
            for (auto* endpoint : owner->getConnectable()) {
                if (endpoint != c && endpoint->getName() == c->getName() &&
                    dynamic_cast<core::TaskInput_BaseConnectable*>(endpoint)) {
                    sameNamedInput = true;
                    break;
                }
            }
        }
        if (attr->hasConnection() && !sameNamedInput) {
            std::cerr << "[AST Load] Signal output '" << c->getName() << "' cannot restore this connection direction." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseSignalOut>(&load);
        AstSaveFactory::add<core::BaseSignalOut>(&save);
    
        return true;
    }();

}

namespace AST_BaseDataListInput {

    static bool save(core::BaseDataListInput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) || save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataListInput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) || load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Data-list input '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataListInput>(&load);
        AstSaveFactory::add<core::BaseDataListInput>(&save);
        AstConnectFactory::add<core::BaseDataListInput>(&connect_link<core::BaseDataListInput>);
    
        return true;
    }();
}

namespace AST_BaseDataListOutput {

    static bool save(core::BaseDataListOutput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr) || save_connections(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataListOutput* c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr) || load_connections(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Data-list output '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataListOutput>(&load);
        AstSaveFactory::add<core::BaseDataListOutput>(&save);
        AstConnectFactory::add<core::BaseDataListOutput>(&connect_link<core::BaseDataListOutput>);
    
        return true;
    }();
}

namespace AST_BaseDataOut {

    static bool save(core::BaseDataOut * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataOut * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasConnection()) {
            std::cerr << "[AST Load] Standalone data output '" << c->getName() << "' cannot restore connections from this attribute." << std::endl;
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Standalone data output '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataOut>(&load);
        AstSaveFactory::add<core::BaseDataOut>(&save);
    
        return true;
    }();

}



namespace AST_BaseDataInterface {

    static bool save(core::BaseDataInterface * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        if (save_proxies(c,attr)) {
            pc->addAttribute(attr);
            attr->bind(c);
        }

        return true;
    }

    static bool load(core::BaseDataInterface * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        if (load_proxies(c,attr)) {
            attr->bind(c);
        }

        if (attr->hasConnection()) {
            std::cerr << "[AST Load] Standalone data output '" << c->getName() << "' cannot restore connections from this attribute." << std::endl;
        }

        if (attr->hasValue()) {
            std::cerr << "[AST Load] Standalone data output '" << c->getName() << "' cannot contain a literal value ('" << attr->getValue() << "')." << std::endl;
        }

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataInterface>(&load);
        AstSaveFactory::add<core::BaseDataInterface>(&save);
    
        return true;
    }();

}

}
