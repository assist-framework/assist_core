#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/ast/AstElement.h>
#include <assist/core/model/BaseData.h>
#include <assist/core/factory/TreeFactory.h>
#include <assist/core/helper/Cast.h>

namespace assist::ast {

// Plugin-registered factory creates the persistence InternalData itself.
// No save flags, modes or state are stored in Assist Core Data.
class AstSaveStatus;
struct AstSaveStatusFactoryTag {
    static AstSaveStatus* defaultHandler(void* completeObject, const std::type_info& runtimeType);
    using Factory = core::TreeFactory<AstSaveStatusFactoryTag, AstSaveStatus*>;
};
using AstSaveStatusFactory = AstSaveStatusFactoryTag::Factory;

class AstWriteOptions : public core::InternalData {
public:
    AstRootElement::SPtr m_loaded_model;
    // A partially restored model may be inspected, but never serialized.
    bool m_loaded_model_complete = true;
    AstInternalDataContainer::SPtr m_loaded_view;
    bool m_write_incremental_model;
    bool m_write_incremental_view;

    AstWriteOptions()
    : m_loaded_model(NULL)
    , m_loaded_view(NULL)
    , m_write_incremental_model(true)
    // A .view is a snapshot of live GUI state, not a historical document.
    // Never merge back GUI elements that no longer exist or failed to load.
    , m_write_incremental_view(false)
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

    AstSaveStatus(Save_Mode m = MODE_NORMAL, bool preserveLoadedValue = false)
    : m_loaded_raw(false)
    , m_mode(m)
    , m_loaded_modifications(-1)
    , m_preserveLoadedValue(preserveLoadedValue)
    {}

    AstSaveStatus(const std::string & l, Save_Mode m = MODE_LOADED,
                  long loaded_modifications = -1)
    : m_loaded_raw(true)
    , m_mode(m)
    , m_loaded(l)
    , m_loaded_modifications(loaded_modifications)
    , m_preserveLoadedValue(false)
    {}

    static AstSaveStatus* forData(core::BaseData* data) {
        if (!data) return nullptr;
        if (auto* existing = data->internalData().get<AstSaveStatus>())
            return existing;
        return AstSaveStatusFactory::invoke(data);
    }

    void setLoadedValue(const std::string& raw, long modifications) {
        m_loaded_raw = true;
        m_loaded = raw;
        m_mode = MODE_LOADED;
        m_loaded_modifications = modifications;
        clearUserEditMark();
    }

    static void markUserEdited(core::BaseData* data) {
        if (auto* status = forData(data)) {
            status->m_userEdited = true;
            status->m_userValue = data->getValueString();
        }
    }

    bool wasUserEdited() const { return m_userEdited; }
    const std::string& userEditedValue() const { return m_userValue; }
    void clearUserEditMark() { m_userEdited = false; m_userValue.clear(); }

    void change_mode() {
        clearUserEditMark();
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
        if (!c) return Decision::OMIT;
        auto* status = forData(c);
        if (status && status->m_userEdited) return Decision::CURRENT;
        switch(status?status->m_mode:MODE_NORMAL) {
        case MODE_FORCE_NOSAVE: return Decision::EXCLUDE;
        case MODE_FORCE_SAVE: return Decision::CURRENT;
        case MODE_LOADED:
            // SOFA keeps XML while running; native Assist retains its previous
            // automatic-modification behavior unless the user explicitly edits.
            if (s_loaded_values_as_current ||
                (!status->m_preserveLoadedValue &&
                 status->m_loaded_modifications >= 0 &&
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
        case Decision::CURRENT: {
            auto* status = forData(c);
            attr->setValue(status && status->m_userEdited
                ? status->m_userValue : c->getValueString());
            return true;
        }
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
    bool m_preserveLoadedValue;
    bool m_userEdited = false;
    std::string m_userValue;
};

// Core's ABI-aware cast handles the complete object pointer from TreeFactory.
// This is the generic native-Assist fallback; plugins can register a subtype.
inline AstSaveStatus* AstSaveStatusFactoryTag::defaultHandler(
    void* completeObject, const std::type_info& runtimeType) {
    auto* data = core::helper::AbiCast::abi_dynamic_cast<core::BaseData>(
        completeObject, runtimeType);
    return data ? data->internalData().get_or_create<AstSaveStatus>() : nullptr;
}

}
