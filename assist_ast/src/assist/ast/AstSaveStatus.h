#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/ast/AstElement.h>
#include <assist/core/model/BaseData.h>

namespace assist::ast {

class AstWriteOptions : public core::InternalData {
public:
    AstRootElement::SPtr m_loaded_model;
//    AstInternalDataContainer::SPtr m_loaded_view;
    bool m_write_incremental_model;

    AstWriteOptions()
    : m_loaded_model(NULL)
//    , m_loaded_view(NULL)
    , m_write_incremental_model(true)
    {}
};

class AstSaveStatus : public core::InternalData {
public:

    typedef std::shared_ptr<AstSaveStatus> SPtr;

    typedef enum {
        MODE_NORMAL,
        MODE_FORCE_NOSAVE,
        MODE_FORCE_SAVE,
        MODE_LOADED,
    } Save_Mode;

    AstSaveStatus(Save_Mode m = MODE_FORCE_NOSAVE)
    : m_loaded_raw(false)
    , m_mode(m)
    {}

    AstSaveStatus(const std::string & l,Save_Mode m = MODE_LOADED)
    : m_loaded_raw(true)
    , m_mode(m)
    , m_loaded(l)
    {}

    void change_mode() {
        if (m_loaded_raw) {
            if (getMode() == AstSaveStatus::MODE_NORMAL) m_mode = MODE_FORCE_SAVE;
            else if (getMode() == AstSaveStatus::MODE_FORCE_SAVE) m_mode = MODE_FORCE_NOSAVE;
            else if (getMode() == AstSaveStatus::MODE_FORCE_NOSAVE) m_mode = MODE_LOADED;
            else m_mode = MODE_NORMAL;
        } else {
            if (getMode() == AstSaveStatus::MODE_NORMAL) m_mode = MODE_FORCE_SAVE;
            else if (getMode() == AstSaveStatus::MODE_FORCE_SAVE) m_mode = MODE_FORCE_NOSAVE;
            else m_mode = MODE_NORMAL;
        }
    }

    bool setAstValue(core::BaseData * c, AstAttribute::SPtr attr) {
        if (m_mode == MODE_FORCE_NOSAVE) return false;

        if (m_mode == MODE_FORCE_SAVE) {
            std::stringstream os;
            os << c->getValueString();
            attr->setValue(os.str());
            return true;
        } else if (m_mode == MODE_NORMAL) {
            if (c->getNbModification() == 0) return false;
            std::string value = c->getValueString();
            if (value == c->getDefaultValueString()) return false;

            std::stringstream os;
            os << c->getValueString();
            attr->setValue(os.str());
            return true;
        } else if (m_mode == MODE_LOADED) {
            attr->setValue(m_loaded);
            return true;
        }

        return false;
    }

    Save_Mode getMode() { return m_mode; }

    void setMode(Save_Mode m) { m_mode = m; }

    const std::string & getLoadedStringValue() { return m_loaded; }

private:
    bool m_loaded_raw;
    Save_Mode m_mode;
    std::string m_loaded;
};

}
