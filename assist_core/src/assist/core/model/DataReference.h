#pragma once

#include <assist/core/model/BaseData.h>

namespace assist::core {

/**
 * Non-owning reference to an existing Assist Data. Unlike a data Link this
 * does not connect components, copy values or alter the graph topology.
 *
 * A source is accepted only if it provides an Allocator lifetime callback.
 * Every access resolves through the live source instead of caching the
 * address of its value (which may change across edits).
 */
class DataReference : public Base {
public:
    DataReference() = default;
    explicit DataReference(BaseData* source) { bind(source); }

    DataReference(const DataReference&) = delete;
    DataReference& operator=(const DataReference&) = delete;
    DataReference(DataReference&&) = delete;
    DataReference& operator=(DataReference&&) = delete;

    ~DataReference() override { reset(); }

    bool bind(BaseData* source) {
        if (source == m_source) return true;
        auto* guard = source ? dynamic_cast<Allocator*>(source) : nullptr;
        if (source && !guard) return false; // preserve prior valid binding
        reset();
        m_source = source;
        m_guard = guard;
        if (m_guard) {
            m_guard->add_delete_callback(this, [this]() {
                m_source = nullptr;
                m_guard = nullptr;
            });
        }
        return true;
    }

    void reset() {
        auto* guard = m_guard;
        m_guard = nullptr;
        m_source = nullptr;
        if (guard) guard->del_delete_callback(this);
    }

    BaseData* source() const { return m_source; }
    bool connected() const { return m_source != nullptr; }

    const std::type_info& getDataTypeInfo() const {
        return m_source ? m_source->getDataTypeInfo() : typeid(void);
    }
    const void* getValueVoid() const {
        return m_source ? m_source->getValueVoid() : nullptr;
    }
    void* beginEditVoid() {
        return m_source ? m_source->beginEditVoid() : nullptr;
    }
    void endEdit() {
        if (m_source) m_source->endEdit();
    }
    template<class T>
    const T* get() const {
        return m_source
            ? helper::AbiCast::abi_dynamic_cast<T>(
                m_source->getValueVoid(), m_source->getDataTypeInfo())
            : nullptr;
    }
    template<class T>
    T* beginEdit() {
        if (!get<T>()) return nullptr;
        return helper::AbiCast::abi_dynamic_cast<T>(
            m_source->beginEditVoid(), m_source->getDataTypeInfo());
    }
    long getNbModification() const {
        return m_source ? m_source->getNbModification() : 0;
    }
    bool isValid() const { return m_source && m_source->isValid(); }

private:
    BaseData* m_source = nullptr;
    Allocator* m_guard = nullptr;
};

} // namespace assist::core
