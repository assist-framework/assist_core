#pragma once

#include <assist/core/model/DataReference.h>
#include <assist/core/model/nodes/DataNode.h>
#include <string>
#include <utility>

namespace assist::core {

/**
 * A positionable DataNode-like view, not another owner of the data.
 * Its source is not an ordinary graph connection and is never returned
 * by getLinked()/connectedTo().
 *
 * The DataReference contract is usable directly from C++ without creating
 * a scene node; this explicit DataView node is intended for GUI placement.
 */
class DataView final : public BaseDataNode {
public:
    DataView() = default;
    ~DataView() override {
        destroySentinelle();
        clearSource();
    }
    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    // Explicit GUI/TS views persist; purely C++-created views do not.
    void setPersistent(bool value) { m_persistent = value; }
    bool isPersistent() const { return m_persistent; }

    static const char* getDescription() {
        return "Non-owning view of another data value, independently positioned.";
    }

    // Never create view->view chains or cyclic source relationships.
    bool bind(BaseData* source) {
        while (auto* view = dynamic_cast<DataView*>(source)) {
            if (view == this) return false;
            source = view->source();
        }
        if (source == this) return false;
        if (source == m_reference.source()) return true;
        if (source && !dynamic_cast<Allocator*>(source)) return false;

        clearSource();
        if (!m_reference.bind(source)) return false;

        if (source) {
            m_sourceGuard = dynamic_cast<Allocator*>(source);
            m_sourceGuard->add_delete_callback(this, [this]() {
                // Do not dereference a signal during its owner's destruction.
                m_sourceGuard = nullptr;
                m_sourceSignal = nullptr;
                m_reference.reset();
                update_validity();
                signal_modification.notify_event(this);
            });

            m_sourceSignal = dynamic_cast<BaseDataSignal*>(source);
            if (!m_sourceSignal) {
                if (auto* param = dynamic_cast<BaseParams*>(source))
                    m_sourceSignal = param->toConnectable();
            }
            if (m_sourceSignal) {
                m_sourceSignal->signal_modification.add_callback_on_event(
                    this, make_trampoline<&DataView::onSourceModification>(this));
                m_sourceSignal->signal_validation.add_callback_on_event(
                    this, make_trampoline<&DataView::onSourceValidation>(this));
                m_sourceSignal->signal_invalidation.add_callback_on_event(
                    this, make_trampoline<&DataView::onSourceInvalidation>(this));
            }
        }

        update_validity();
        signal_modification.notify_event(this);
        return true;
    }

    BaseData* source() const { return m_reference.source(); }

    // A saved view keeps its symbolic path even if the referenced source is
    // temporarily missing. Never persist the raw address or cached value.
    void rememberSourcePath(std::string node, std::string attribute) {
        m_sourcePathNode = std::move(node);
        m_sourcePathAttribute = std::move(attribute);
    }
    const std::string& sourcePathNode() const { return m_sourcePathNode; }
    const std::string& sourcePathAttribute() const { return m_sourcePathAttribute; }

    void clearSource() {
        auto* guard = m_sourceGuard;
        m_sourceGuard = nullptr;
        if (guard) guard->del_delete_callback(this);
        if (m_sourceSignal) {
            // Remove this instance, not every view listening to that source.
            m_sourceSignal->signal_modification.remove_callback_on_event(
                make_trampoline<&DataView::onSourceModification>(this));
            m_sourceSignal->signal_validation.remove_callback_on_event(
                make_trampoline<&DataView::onSourceValidation>(this));
            m_sourceSignal->signal_invalidation.remove_callback_on_event(
                make_trampoline<&DataView::onSourceInvalidation>(this));
            m_sourceSignal = nullptr;
        }
        m_reference.reset();
        update_validity();
    }

    Iterable<BaseConnectable> getConnectable() const override {
        return makeMultiIterable<BaseConnectable>()
            .addSingle(this)
            .add(BaseNode::getConnectable());
    }
    void init_value() override { update_validity(); }

    std::string getValueString() const override {
        return source() ? source()->getValueString() : "Disconnected view";
    }
    std::string getDefaultValueString() const override {
        return source() ? source()->getDefaultValueString() : std::string{};
    }
    void setValueString(const std::string& value) override {
        if (source()) source()->setValueString(value);
    }
    const void* getValueVoid() const override { return m_reference.getValueVoid(); }
    void* beginEditVoid() override { return m_reference.beginEditVoid(); }
    void endEdit() override { m_reference.endEdit(); }
    long getNbModification() const override { return m_reference.getNbModification(); }
    const std::type_info& getDataTypeInfo() const override {
        return m_reference.getDataTypeInfo();
    }
    bool isValid() const override { return m_reference.isValid(); }
    bool isLocalValid() const override { return false; }

    void copyVoidValueFromData(BaseData* data) override {
        if (source()) source()->copyVoidValueFromData(data);
    }
    void copyVoidValueToData(BaseData* data) const override {
        if (source()) source()->copyVoidValueToData(data);
    }

    // The alias relationship never creates a normal graph Link.
    bool canConnect(BaseDataSignal*, std::stringstream* error = nullptr) const override {
        if (error) *error << "DataView is an alias: bind its source instead.";
        return false;
    }
    void connect(BaseDataSignal*) override {}
    void disconnect(BaseDataSignal*) override {}
    BaseDataSignal* getLinked() const override { return nullptr; }
    bool isConnected(const BaseDataSignal*) const override { return false; }
    // LinkOut can write through the view to its bound source. The alias is
    // still established only by bind(), never by a normal source connection.
    bool isInputConnectable() const override { return true; }
    // Consumers may connect to the view as an output; the *source alias*
    // itself remains invisible and is not an ordinary graph connection.
    bool isOutputConnectable() const override { return true; }
    Iterable<BaseConnectable> connectedTo() const override {
        return makeEmptyIterable<BaseConnectable>();
    }

private:
    bool updateDataValid() override { return m_reference.isValid(); }

    void onSourceModification(TaskEvent_Modification* event) {
        update_validity();
        signal_modification.notify(event);
    }
    void onSourceValidation(TaskEvent_DataValidation*) { update_validity(); }
    void onSourceInvalidation(TaskEvent_DataInvalidation*) { update_validity(); }

    DataReference m_reference;
    std::string m_sourcePathNode;
    std::string m_sourcePathAttribute;
    bool m_persistent = false;
    Allocator* m_sourceGuard = nullptr;
    BaseDataSignal* m_sourceSignal = nullptr;
};

} // namespace assist::core
