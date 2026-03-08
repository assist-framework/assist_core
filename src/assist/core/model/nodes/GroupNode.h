#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/BlockLink.h>

namespace assist::core {

class GroupNode : public virtual BaseNode, public virtual BaseNodeContext {
public:

    class GroupLinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
    public:

        using LinkVariant = std::variant<core::BaseDataLinkIn*, core::BaseDataSignal*>;

        GroupLinkInputMultiplexor(BaseNodeContext * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorLinkInputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_data)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_list)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->connect(s);
            for (auto l : m_multiplex_data) l->connect(s);
            for (auto l : m_multiplex_list) l->connect(s);
        }

        void disconnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
            for (auto l : m_multiplex_data) l->disconnect(s);
            for (auto l : m_multiplex_list) l->disconnect(s);
        }

        void add_connectable(BaseConnectable * s) {
            if (auto link = dynamic_cast<core::BaseDataLinkIn*>(s)) {
                m_multiplex_link.insert(link);
            } else if (auto link = dynamic_cast<core::BaseDataSignal*>(s)) {
                m_multiplex_data.insert(link);
            } else if (auto link = dynamic_cast<core::BaseDataListInput*>(s)) {
                m_multiplex_list.insert(link);
            }
        }

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        Iterable<BaseConnectable> getInputConnectable() override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_link)
                    .addContainer(m_multiplex_data)
                    .addContainer(m_multiplex_list);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<core::BaseDataLinkIn*> m_multiplex_link;
        std::unordered_set<core::BaseDataSignal*> m_multiplex_data;
        std::unordered_set<core::BaseDataListInput*> m_multiplex_list;
    };

    class GroupLinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
    public:

        GroupLinkOutputMultiplexor(BaseNodeContext * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorLinkOutputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link)
                if (! l->canConnect(s)) return false;
            return true;
        }

        void connect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->connect(s);
        }

        void disconnect(core::BaseDataSignal * s) const override {
            for (auto l : m_multiplex_link) l->disconnect(s);
        }

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {
            if (auto link = dynamic_cast<core::BaseDataLinkOut*>(s)) {
                m_multiplex_link.insert(link);
            }
        }

        Iterable<BaseConnectable> getOutputConnectable() override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_link);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<core::BaseDataLinkOut*> m_multiplex_link;
    };

    class GroupSignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
    public:

        GroupSignalInputMultiplexor(BaseNodeContext * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorSignalInputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal)
                if (! l->canConnect(s)) return false;
            for (auto l : m_multiplex_any_signal)
                if (! l->canConnect(s)) return false;
            return false;
        }

        void connect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal) l->connect(s);
            for (auto l : m_multiplex_any_signal) l->connect(s);
        }

        void disconnect(BaseSignal * s) const override {
            for (auto l : m_multiplex_signal) l->disconnect(s);
            for (auto l : m_multiplex_any_signal) l->disconnect(s);
        }

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {
            if (auto link = dynamic_cast<core::TaskInput_BaseConnectable*>(s)) {
                if (link->getTypeInfo() == m_type) {
                    m_multiplex_signal.insert(link);
                }
            } else if (auto link = dynamic_cast<core::TaskInput_OnAnySignal::Policy*>(s)) {
                m_multiplex_any_signal.insert(link);
            }
        }

        Iterable<BaseConnectable> getInputConnectable() override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_signal)
                    .addContainer(m_multiplex_any_signal);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<TaskInput_BaseConnectable *> m_multiplex_signal;
        std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any_signal;
    };

    class GroupSignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
    public:

        GroupSignalOutputMultiplexor(BaseNodeContext * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorSignalOutputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal)
                if (! l->canConnect(s)) return false;
            return false;
        }

        void connect(TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal) l->connect(s);
        }

        void disconnect(TaskInput_BaseConnectable * s) const override {
            for (auto l : m_multiplex_signal) l->disconnect(s);
        }

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {
            if (auto signal = dynamic_cast<core::BaseSignalOut*>(s)) {
                m_multiplex_signal.insert(signal);
            }
        }

        Iterable<BaseConnectable> getOutputConnectable() override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_signal);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<BaseSignalOut*> m_multiplex_signal;
    };

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    ContainerContext * getParent() override { return m_context; }

    BaseBlockAccessorInput * exportInput(BaseConnectable * c) override {
        for (auto & in : m_exported_inputs) {
            if (auto exp = dynamic_cast<core::BlockInput*>(in.get())) {
                if (c == exp->getInput()) return exp;
            }
        }

        auto res = std::make_shared<core::BlockInput>(c,this);
        m_exported_inputs.insert(res);
        return res.get();
    }

    BaseBlockAccessorOutput * exportOutput(BaseConnectable * c) override {
        for (auto & out : m_exported_outputs) {
            if (auto exp = dynamic_cast<core::BlockOutput*>(out.get())) {
                if (c == exp->getOutput()) return exp;
            }
        }

        auto res = std::make_shared<core::BlockOutput>(c,this);
        m_exported_outputs.insert(res);
        return res.get();
    }

    Iterable<core::BaseBlockAccessorInput> getInputs() { return makeContainerIterable<BaseBlockAccessorInput>(m_exported_inputs); }

    Iterable<core::BaseBlockAccessorOutput> getOutputs() { return makeContainerIterable<BaseBlockAccessorOutput>(m_exported_outputs); }

    void addInput(std::shared_ptr<core::BaseBlockAccessorInput> in) { m_exported_inputs.insert(in); }

    void addOutput(std::shared_ptr<core::BaseBlockAccessorOutput> out) { m_exported_outputs.insert(out); }

    void delInput(core::BaseBlockAccessorInput * in) {
        auto it = std::find_if(m_exported_inputs.begin(), m_exported_inputs.end(),
            [in](const std::shared_ptr<core::BaseBlockAccessorInput>& ptr) {
                return ptr.get() == in;
            });

        if (it != m_exported_inputs.end())
            m_exported_inputs.erase(it);
    }

    void delOutput(core::BaseBlockAccessorOutput * out) {
        auto it = std::find_if(m_exported_outputs.begin(), m_exported_outputs.end(),
            [out](const std::shared_ptr<core::BaseBlockAccessorOutput>& ptr) {
                return ptr.get() == out;
            });

        if (it != m_exported_outputs.end())
            m_exported_outputs.erase(it);
    }

    Iterable<core::BaseConnectable> getConnectable() override {
        return makeMultiIterable<core::BaseConnectable>()
                .addTransform(m_params,[](BaseParams * p){ return p->getConnectable(); })
                .addContainer(m_exported_inputs)
                .addContainer(m_exported_outputs);
    }

private:
    std::unordered_set<std::shared_ptr<core::BaseBlockAccessorInput>> m_exported_inputs;
    std::unordered_set<std::shared_ptr<core::BaseBlockAccessorOutput>> m_exported_outputs;

};

}

