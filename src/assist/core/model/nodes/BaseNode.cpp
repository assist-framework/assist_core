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
, d_name(initParams(&d_name, "name", "Name of the component"))
, d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
, m_internalData(this)
{
    d_name.addCallback([this](){
        if (d_name.getValue() == m_name) return;
//        if (Context::getRootContext()->acceptChangeName(this,m_name)) {
//            m_name = d_name.getValue();
//        } else {

//        }
        const std::string& name = d_name.getValue();
        if (name.empty()) {
            std::cerr << "Cannot set empty name" << std::endl;
//            d_name.setValue(m_name);
            return;
        }

        if (name.find(".") != std::string::npos) {
            std::cerr << "Name (id) cannot contain '.' character" << std::endl;
//            d_name.setValue(m_name);
            return;
        }

        if (! Context::getRootContext()->isFreeId(name)) {
            std::cerr << "Error cannot move id of " << getName() << " to id " << name << " since another component has already this name" << std::endl;
//            d_name.setValue(m_name);
            return;
        }

        m_name = name;
    });
}

}
