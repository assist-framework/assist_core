#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {

void BaseConnectableLink::connect(BaseConnectable * l) {
    BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
    if (d) doConnect(d);
}

void BaseConnectableLink::disconnect(BaseConnectable * l) {
    BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
    if (d) doDisconnect(d);
}

}
