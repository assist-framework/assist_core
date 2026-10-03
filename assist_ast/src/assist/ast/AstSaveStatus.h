#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/ast/AstElement.h>
#include <assist/core/model/BaseData.h>

namespace assist::ast {

class AstWriteOptions : public core::InternalData {
public:
    AstRootElement::SPtr m_loaded_model;
    AstInternalDataContainer::SPtr m_loaded_view;
    bool m_write_incremental_model;

    AstWriteOptions()
    : m_loaded_model(NULL)
    , m_loaded_view(NULL)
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

    AstSaveStatus(Save_Mode m = MODE_NORMAL)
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

    enum class Decision { OMIT, CURRENT, LOADED, EXCLUDE };

    static Decision effectiveDecision(core::BaseData * c) {
        auto * status=c->internalData().get<AstSaveStatus>();
        switch(status?status->m_mode:MODE_NORMAL) {
        case MODE_FORCE_NOSAVE: return Decision::EXCLUDE;
        case MODE_FORCE_SAVE: return Decision::CURRENT;
        case MODE_LOADED: return Decision::LOADED;
        case MODE_NORMAL:
            return c->getValueString()!=c->getDefaultValueString() ? Decision::CURRENT : Decision::OMIT;
        }
        return Decision::OMIT;
    }

    static bool writeAstValue(core::BaseData * c,AstAttribute::SPtr attr) {
        switch(effectiveDecision(c)) {
        case Decision::CURRENT: attr->setValue(c->getValueString());return true;
        case Decision::LOADED:
            attr->setValue(c->internalData().get<AstSaveStatus>()->m_loaded);
            return true;
        case Decision::OMIT:
        case Decision::EXCLUDE: return false;
        }
        return false;
    }

    bool setAstValue(core::BaseData * c, AstAttribute::SPtr attr) { return writeAstValue(c,attr); }

    Save_Mode getMode() { return m_mode; }

    void setMode(Save_Mode m) { m_mode = m; }

    const std::string & getLoadedStringValue() { return m_loaded; }

private:
    bool m_loaded_raw;
    Save_Mode m_mode;
    std::string m_loaded;
};

}
