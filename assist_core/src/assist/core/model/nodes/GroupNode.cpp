#include <assist/core/model/nodes/GroupNode.h>
#include <assist/core/ObjectFactory.h>

namespace assist::core {

int GroupClass = ObjectFactory::RegisterObject()
.add<GroupNode>();

}
