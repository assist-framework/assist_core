#include <assist/core/model/links/BaseLinks.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {

void BaseConnectableLink::addInput(BaseConnectable * l) {
    BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
    if (d) addDataInput(d);
}

void BaseConnectableLink::addOutput(BaseConnectable * l) {
    BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
    if (d) addDataOutput(d);
}

void BaseConnectableLink::delInput(BaseConnectable * l) {
    if (l==NULL) delDataInput(NULL);
    else {
        BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
        if (d) delDataInput(d);
    }
}

void BaseConnectableLink::delOutput(BaseConnectable * l) {
    if (l==NULL) delDataOutput(NULL);
    else {
        BaseDataContainer * d = dynamic_cast<BaseDataContainer *>(l);
        if (d) delDataOutput(d);
    }
}

}
