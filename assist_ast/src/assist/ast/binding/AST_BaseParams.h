#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstSaveStatus.h>
#include <assist/ast/binding/AST_Utils.h>

namespace assist::ast {

namespace AST_BaseData {

    bool save(core::BaseData * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = AstAttribute::create(c->getName());
        bool saved = save_value(c, attr);
        if (auto* param = dynamic_cast<core::BaseParams*>(c)) {
            // Pure GUI Params have no connector. In a BaseNode, the
            // persistent ConnectableParam is the actual graph endpoint.
            if (auto* input = param->toConnectable())
                saved |= save_connections(input, attr);
        }
        if (saved) {
            attr->bind(c);
            pc->addAttribute(attr);
        }

        return true;
    }

    bool load(core::BaseData * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) return true;

        bool loaded = load_value(c, attr);
        if (auto* param = dynamic_cast<core::BaseParams*>(c)) {
            if (auto* input = param->toConnectable())
                loaded |= load_connections(input, attr);
        }
        if (loaded) attr->bind(c);

        return true;
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseData>(&load);
        AstSaveFactory::add<core::BaseData>(&save);
    
        return true;
    }();

}

namespace AST_BaseParams {

    bool save(core::BaseDataSignal * c, AstElement * component) {
        return AST_BaseData::save(c,component);
    }

    bool load(core::BaseDataSignal * c, AstElement * parent) {
        return AST_BaseData::load(c,parent);
    }

    inline const bool initPlugin = []() {
        AstLoadFactory::add<core::BaseDataSignal>(&load);
        AstSaveFactory::add<core::BaseDataSignal>(&save);
    
        return true;
    }();

}

}

