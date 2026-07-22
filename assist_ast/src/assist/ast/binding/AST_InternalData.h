#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>

namespace assist::ast {

namespace AST_InternalData {

    bool load(core::InternalData * id, AstElement * elmt) {
        for (auto attr : elmt->attributes()) {
            if (auto p = id->getParam(attr->Value())) {
                p->setValueString(attr->get().c_str());
                elmt->bind(p);
            }
        }
        return true;
    }

    bool save(core::InternalData * id, AstElement * elmt) {
        for (auto p : id->getParams()) {
            elmt->addAttribute(p->getName(), p->getValueString());
            elmt->bind(p);
        }

        return true;
    }


    static void initPlugin(void) __attribute__((constructor));
    static void initPlugin(void) {
        AstLoadFactory::add<core::InternalData>(&load);
        AstSaveFactory::add<core::InternalData>(&save);
    ;

    }

}

}
