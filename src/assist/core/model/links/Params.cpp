#include <assist/core/model/links/Params.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {

BaseDataSignal* ParamsContainer::getParam(const std::string & name) {
    for (auto it=m_vecData.cbegin();it!=m_vecData.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}

BaseDataSignal* ParamsContainer::getParam(const BaseData * p) {
    for (auto it=m_vecData.cbegin();it!=m_vecData.cend();it++) {
        if (*it == p) return (*it);
    }
    return NULL;
}

void ParamsContainer::setParam(const std::string & name, const std::string & value) {
    for (auto it = getParams().cbegin(); it != getParams().cend(); it++) {
        auto data = *it;

        if (data->getName() == name) {
            data->setValueString(value.c_str());
            return;
        }
    }
}

}
