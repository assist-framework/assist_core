#pragma once

#include <assist/core/model/InternalData.h>
#include <assist/core/model/links/Params.h>

namespace assist::core {

/// Internal data containing the help of the component
class InternalDataHelp : public InternalDataContainer::InternalDataWithParams {
public:
    typedef std::shared_ptr<InternalDataHelp> SPtr;
    typedef std::weak_ptr<InternalDataHelp> WPtr;

    Params<std::string> d_help;

    InternalDataHelp()
    : d_help(initParams(&d_help,"help","Help of the owner ofject")) {}
};

}
