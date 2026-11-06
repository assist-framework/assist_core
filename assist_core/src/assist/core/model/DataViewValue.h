#pragma once

#include <memory>
#include <utility>

namespace assist::core {

/**
 * Small typed, non-owning value view with a weak lifetime token.
 *
 * Value views can be stored inside DataOut<T> without introducing a graph
 * connection or owning/copying the referenced numerical object. Copies share
 * the same rebinding state (as historical solver VectorViews already do).
 *
 * A weak token is mandatory: an expired object is never dereferenced.
 */
template<class T>
class DataViewValue {
    struct State {
        T* value = nullptr;
        std::weak_ptr<void> lifetime;
    };
public:
    DataViewValue() : m_state(std::make_shared<State>()) {}

    DataViewValue(T* value, std::weak_ptr<void> lifetime)
        : DataViewValue() {
        bind(value, std::move(lifetime));
    }

    T* get() const {
        return !m_state->lifetime.expired() ? m_state->value : nullptr;
    }

    void bind(T* value, std::weak_ptr<void> lifetime) const {
        m_state->value = value;
        m_state->lifetime = std::move(lifetime);
    }

private:
    std::shared_ptr<State> m_state;
};

} // namespace assist::core
