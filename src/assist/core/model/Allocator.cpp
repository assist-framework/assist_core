#include <map>
#include <cmath>
#include <functional>
#include <string>
#include <assist/core/model/Context.h>

namespace assist::core {

Iterable<BaseParams> ParamsContainer::getParams() const {
    return makeContainerIterable<BaseParams>(m_params);
}

Iterable<BaseConnectable> ParamsContainer::getConnectableParams() const {
    Iterable<BaseParams> params = getParams();
    return makeFilterIterable<BaseConnectable>(params,[](BaseParams* p){ return p->getConnectable(); });
}


void Allocator::notify_delete_to_listeners() const {
    auto & map = core::Context::getRootContext()->m_allocator_map;

    auto it = map.find(this);
    if (it != map.cend()) {
        auto copy = it->second;
        for (auto it_cb = copy.cbegin();it_cb != copy.cend();it_cb++) {
            it_cb->second();
        }

        for (auto it = map.begin();it!=map.cend();it++) {
            it->second.erase(this);
        }
        map.erase(this);
    }
}

void Allocator::add_delete_callback(Allocator * key,std::function<void()> f) {
    auto & map = core::Context::getRootContext()->m_allocator_map;
    map[this][key] = f;
}

void Allocator::del_delete_callback(Allocator * key) {
    auto & map = core::Context::getRootContext()->m_allocator_map;
    auto it = map.find(this);
    if (it != map.cend()) {
        it->second.erase(key);
    }
}


}
