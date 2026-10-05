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
    bool m_write_incremental_view;

    AstWriteOptions()
    : m_loaded_model(NULL)
    , m_loaded_view(NULL)
    , m_write_incremental_model(true)
    , m_write_incremental_view(true)
    {}
};

class AstSaveStatus : public core::InternalData {
public:
    /// Temporarily serialize MODE_LOADED values from their live BaseData state.
    /// View files represent mutable GUI state, whereas model incremental saves
    /// keep the historical loaded representation unless this guard is active.
    class ScopedLoadedValuesAsCurrent {
    public:
        ScopedLoadedValuesAsCurrent()
        : m_previous(s_loaded_values_as_current)
        {
            s_loaded_values_as_current = true;
        }

        ~ScopedLoadedValuesAsCurrent()
        {
            s_loaded_values_as_current = m_previous;
        }

        ScopedLoadedValuesAsCurrent(const ScopedLoadedValuesAsCurrent&) = delete;
        ScopedLoadedValuesAsCurrent& operator=(const ScopedLoadedValuesAsCurrent&) = delete;

    private:
        bool m_previous;
    };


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
    , m_loaded_modifications(-1)
    {}

    AstSaveStatus(const std::string & l, Save_Mode m = MODE_LOADED,
                  long loaded_modifications = -1)
    : m_loaded_raw(true)
    , m_mode(m)
    , m_loaded(l)
    , m_loaded_modifications(loaded_modifications)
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
        case MODE_LOADED:
            // Keep the exact loaded representation while the value is untouched,
            // but serialize the live value after an edit. This preserves source
            // formatting on a no-op round trip without discarding user changes.
            if (s_loaded_values_as_current ||
                (status->m_loaded_modifications >= 0 &&
                 c->getNbModification() != status->m_loaded_modifications))
                return Decision::CURRENT;
            return Decision::LOADED;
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
    inline static thread_local bool s_loaded_values_as_current = false;

    bool m_loaded_raw;
    Save_Mode m_mode;
    std::string m_loaded;
    long m_loaded_modifications;
};

}
