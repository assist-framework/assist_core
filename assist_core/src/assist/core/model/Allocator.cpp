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
    if (it == map.end()) return;

    // A callback may disconnect itself or destroy another connectable. Remove
    // this allocator first so nested notifications cannot invalidate `it` or
    // dispatch the same callbacks twice.
    auto callbacks = std::move(it->second);
    map.erase(it);
    for (const auto & callback : callbacks) {
        // Destruction order can leave an explicitly disconnected listener as
        // an empty std::function. Calling it is undefined for this cleanup
        // path (and used to jump through a null target), while there is no
        // listener left to notify in that case.
        if (callback.second)
            callback.second();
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
