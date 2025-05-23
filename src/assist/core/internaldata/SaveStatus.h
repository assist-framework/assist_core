#pragma once

#include <assist/core/model/InternalData.h>

namespace assist::core {

/// Small Internal to change saving status of data
class SaveStatus : public core::InternalData {
public:

    typedef std::shared_ptr<SaveStatus> SPtr;

    virtual bool save(core::BaseParams * , std::ostringstream & ) = 0;
};

}
