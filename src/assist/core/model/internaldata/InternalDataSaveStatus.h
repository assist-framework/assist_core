#pragma once

#include <assist/core/model/InternalData.h>

namespace assist::core {

/// Small Internal to change saving status of data
class SaveStatus : public core::InternalData {
public:

    typedef std::shared_ptr<SaveStatus> SPtr;

    virtual unsigned mode() { return m_mode; }

    virtual void change_mode() = 0;

protected:
    unsigned m_mode;
};


/// Small Internal to change saving status of data
class DefaultLoadedSaveStatus : public SaveStatus {
public:

    typedef std::shared_ptr<DefaultLoadedSaveStatus> SPtr;

    void change_mode() override {
        m_mode++;
        if (m_mode>=2) m_mode = 0;
    }
};

}
