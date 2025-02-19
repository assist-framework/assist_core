#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>
#include <assist/core/model/BaseLinks.h>
#include <assist/core/model/links/DataLinks.h>

namespace assist::core {

static unsigned s_nb_created_nodes = 0;

BaseNode::BaseNode()
: InternalDataOwner()
, sout(this)
, serr(this)
, sendl(this)
, d_name(initParams(&d_name, "name", "Name of the component"))
, d_printLog(initParams(&d_printLog, false, "printLog", "Print the log of the component on terminal"))
, m_internalData(this)
, m_id((size_t) this)
{
    s_nb_created_nodes++;
}

void BaseNode::registerParameter(BaseParameter * l) {
    for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
        if ((*it).get() == l) return;
    }

    if (l->getOwner()!=NULL)
        l->getOwner()->unregisterConnectable(l);

    m_params.push_back(l->createShared());
    l->setOwner(this);
}

void BaseNode::unregisterParameter(BaseParameter * l) {
    for (auto it=m_params.cbegin();it!=m_params.cend();it++) {
        if ((*it).get() == l) {
            m_params.erase(it);
            return;
        }
    }

}

unsigned BaseNode::getNbCreatedNodes() { return s_nb_created_nodes; }

}
