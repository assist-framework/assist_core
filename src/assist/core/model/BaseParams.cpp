#include <assist/core/model/BaseParams.h>
#include <assist/core/model/BaseData.h>

namespace assist::core {

static std::set<InternalDataContainer*> s_registered_internal_data;

std::weak_ptr<BaseParams> ParamsContainer::getParam(const std::string & name) {
    for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return typename std::weak_ptr<BaseParams>();
}

std::weak_ptr<BaseParams> ParamsContainer::getParam(const BaseParams * p) {
    for (auto it=m_setData.cbegin();it!=m_setData.cend();it++) {
        if ((*it).get() == p) return (*it);
    }
    return typename std::weak_ptr<BaseParams>();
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
