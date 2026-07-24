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
        if (save_value(c,attr)) {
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

        if (load_value(c,attr)) {
            attr->bind(c);
        }

        return true;
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseData>(&load);
        AstSaveFactory::add<core::BaseData>(&save);
    }

}

namespace AST_BaseParams {

    bool save(core::BaseDataSignal * c, AstElement * component) {
        return AST_BaseData::save(c,component);
    }

    bool load(core::BaseDataSignal * c, AstElement * parent) {
        return AST_BaseData::load(c,parent);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::BaseDataSignal>(&load);
        AstSaveFactory::add<core::BaseDataSignal>(&save);
    }

}

}

