#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/BaseData.h>
#include <assist/ast/AstFactory.h>
#include <assist/ast/AstSaveStatus.h>

namespace assist::ast {

namespace AST_BaseData {

    bool save(core::BaseData * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        if (AstSaveStatus * s = c->internalData().get<AstSaveStatus>()) {
            auto attr = AstAttribute::create(c->getName());
            if (s->setAstValue(c,attr)) {
                attr->bind(c);
                pc->addAttribute(c->getName(),attr);
            }
        } else {
            std::string value = c->getValueString();
            if (value == c->getDefaultValueString()) return true;
            if (c->getNbModification() == 0) return true;

            auto attr = AstAttribute::create(c->getName());
            attr->setValue(value);
            attr->bind(c);
            pc->addAttribute(c->getName(), attr);
        }

        return true;
    }

    bool load(core::BaseData * c, AstElement * elmt) {
        AstParamContainer * pc = elmt->as<AstParamContainer>();
        if (!pc) return false;

        auto attr = pc->getAttribute(c->getName());
        if (! attr) {
            std::cerr << "[AST] " << pc->getClassName() << " has no BaseData attribute " << c->getName() << std::endl;
            return true;
        }

        if (attr->hasValue()) {
            //This cast is needed to use the specialization of string that read the full string until the end (not stopping at end line)
            c->setValueString(attr->getValue());
            c->internalData().get_or_create<AstSaveStatus>(attr->getValue(), AstSaveStatus::MODE_NORMAL);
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

