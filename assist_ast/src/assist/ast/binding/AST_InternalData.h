#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/binding/AST_Container.h>

namespace assist::ast {

namespace AST_InternalData {

    bool load(core::InternalData * id, AstElement * elmt) {
        return AST_ParamsContainer::load(id,elmt);
    }

    bool save(core::InternalData * id, AstElement * elmt) {
        return AST_ParamsContainer::save(id,elmt);
    }

    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::InternalData>(&load);
        AstSaveFactory::add<core::InternalData>(&save);
    ;

    }

}

}
