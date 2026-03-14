#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/ProxyLink.h>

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

        Iterable<BaseConnectable> getInputConnectable() const override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_link)
                    .addContainer(m_multiplex_data)
                    .addContainer(m_multiplex_list);
        }

        bool canExportInput() const { return true; }

        bool canExportOutput() const { return false; }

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

        Iterable<BaseConnectable> getOutputConnectable() const override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_link);
        }

        bool canExportInput() const { return false; }

        bool canExportOutput() const { return true; }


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

        Iterable<BaseConnectable> getInputConnectable() const override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_signal)
                    .addContainer(m_multiplex_any_signal);
        }

        bool canExportInput() const { return true; }

        bool canExportOutput() const { return false; }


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

        Iterable<BaseConnectable> getOutputConnectable() const override {
            return core::makeMultiIterable<BaseConnectable>()
                    .addContainer(m_multiplex_signal);
        }

        bool canExportInput() const { return false; }

        bool canExportOutput() const { return true; }


    private:
        const std::type_info & m_type;
        std::unordered_set<BaseSignalOut*> m_multiplex_signal;
    };

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    ContainerContext * getParent() override { return m_context; }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams());
                // .addTransform(m_proxy_input,[](const std::shared_ptr<ProxyInput> & in) { return &in; })
                // .addTransform(m_proxy_output,[](const std::shared_ptr<ProxyOutput> & out) { return &out; });
                // .addContainer(m_exported_inputs)
                // .addContainer(m_exported_outputs);
    }


    void addMultiplexInput(std::shared_ptr<core::BaseMultiplexAccessorInput> /*in*/) {

    }

    void addMultiplexOutput(std::shared_ptr<core::BaseMultiplexAccessorOutput> /*out*/) {

    }

    InputProxy * exportInput(BaseConnectable * c, std::string name) override {
        if(auto * i = isExportedAsInput(c)) return i;

        std::shared_ptr<InputProxy> res;

        if(name.empty()) res = std::make_shared<InputProxy>(c,this);
        else res = std::make_shared<InputProxy>(c, this, name);

        m_proxy_input.insert(res);
        return res.get();
    }

    OutputProxy * exportOutput(BaseConnectable * c, std::string name) override {
        if(auto * o = isExportedAsOutput(c)) return o;

        std::shared_ptr<OutputProxy> res;

        if(name.empty()) res = std::make_shared<OutputProxy>(c, this);
        else res = std::make_shared<OutputProxy>(c, this, name);

        m_proxy_output.insert(res);
        return res.get();
    }

    void unExportInput(BaseConnectable * in) override {
        auto pos = std::find_if(
            m_proxy_input.begin(),
            m_proxy_input.end(),
            [in](const std::shared_ptr<InputProxy>& p) {
                return p->getConnectable() == in;
            });

        if (pos != m_proxy_input.end()) {
            m_proxy_input.erase(pos);
            if (BaseNodeContext * node_ctx = dynamic_cast<BaseNodeContext *>(m_context)) {
                BaseNodeContext::unExportInput(node_ctx,in);
            }
        }
    }

    void unExportOutput(BaseConnectable * out) override {
        auto pos = std::find_if(
            m_proxy_output.begin(),
            m_proxy_output.end(),
            [out](const std::shared_ptr<OutputProxy>& p) {
                return p->getConnectable() == out;
            });

        if (pos != m_proxy_output.end()) {
            m_proxy_output.erase(pos);
            if (BaseNodeContext * node_ctx = dynamic_cast<BaseNodeContext *>(m_context)) {
                BaseNodeContext::unExportOutput(node_ctx,out);
            }
        }
    }

private:
    // std::unordered_set<std::shared_ptr<core::BaseBlockAccessorInput>> m_exported_inputs;
    // std::unordered_set<std::shared_ptr<core::BaseBlockAccessorOutput>> m_exported_outputs;

};

}

