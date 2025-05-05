#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/Context.h>

namespace assist::core {

bool BaseNode::NodeNameParam::update(const std::string & name) {
    if (name == m_name) return true;

    if (name.empty()) {
        std::cerr << "Cannot set empty name" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (name.find(".") != std::string::npos) {
        std::cerr << "Name (id) cannot contain '.' character" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    if (! core::Context::getRootContext()->isFreeId(name)) {
        std::cerr << "Error cannot change name of " << m_node->getName() << " to id " << name << " since another component has already this name" << std::endl;
        //            d_name.setValue(m_name);
        return false;
    }

    m_name = name;
    return true;
}

BaseNode::BaseNode()
: InternalDataOwner()
, sout(this)
, serr(this)
, sendl(this)
, d_name(initParams(&d_name, NodeNameParam(this), "name", "Name of the component"))
, d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
, m_internalData(this)
{}

}
