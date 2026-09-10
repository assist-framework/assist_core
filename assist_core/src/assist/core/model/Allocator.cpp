#include <cmath>
#include <functional>
#include <assist/core/model/Context.h>

namespace assist::core {

Iterable<BaseParams> ParamsContainer::getParams() const {
    return makeContainerIterable<BaseParams>(m_params);
}

Iterable<BaseConnectable> ParamsContainer::getConnectableParams() const {
    return makeFilterIterable<BaseConnectable>(getParams(),[](BaseParams* p){ return p->toConnectable(); });
}


void Allocator::notify_delete_to_listeners() const {
    auto & map = core::RootContext::getRootContext()->m_allocator_map;

    auto it = map.find(this);
    if (it != map.cend()) {
        auto copy = it->second;
        for (auto it_cb = copy.cbegin();it_cb != copy.cend();it_cb++) {
            it_cb->second();
        }
        map.erase(this);
    }
}

void Allocator::add_delete_callback(Base *key, std::function<void()> f) {
    auto & map = core::RootContext::getRootContext()->m_allocator_map;
    map[this][key] = f;
}

void Allocator::del_delete_callback(Base * key) {
    auto & map = core::RootContext::getRootContext()->m_allocator_map;
    auto it = map.find(this);
    if (it != map.cend()) {
        it->second.erase(key);
    }
}


}
