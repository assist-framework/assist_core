#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/Context.h>

namespace assist::core {

BaseNode::BaseNode()
: InternalDataOwner()
, sout(this)
, serr(this)
, sendl(this)
, d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
, m_internalData(this)
{}


void BaseNode::setName(const std::string & name) {
    if (getName() == name) return;

    if (name.empty()) {
        std::cerr << "Cannot set empty name" << std::endl;
        return;
    }

    if (name.find(".") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '.' character" << std::endl;
        return;
    }

    if (! Context::getRootContext()->isFreeId(name)) {
        std::cerr << "Error cannot move id of " << getName() << " to id " << name << " since another component has already this name" << std::endl;
        return;
    }

    m_name = name;
}

}
