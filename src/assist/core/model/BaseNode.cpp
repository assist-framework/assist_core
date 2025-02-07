#include <assist/core/model/BaseData.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

static unsigned s_nb_created_nodes = 0;

BaseNode::BaseNode()
: InternalDataOwner()
, m_id((size_t) this)
, m_group_id(0) {
    s_nb_created_nodes++;
}


unsigned BaseNode::getNbCreatedNodes() { return s_nb_created_nodes; }

}
