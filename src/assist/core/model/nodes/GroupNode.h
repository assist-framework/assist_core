#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/BlockLink.h>

namespace assist::core {

class GroupNode : public virtual BaseNode, public virtual BaseNodeOwner {
public:

    class GroupLinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
    public:

        using LinkVariant = std::variant<core::BaseDataLinkIn*, core::BaseDataSignal*>;

        GroupLinkInputMultiplexor(UniqueNameContainer * owner,const char * name,const std::type_info & info)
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

        core::Iterable<BaseConnectable>::AnyIterable getConnectable() override {
            return core::makeMultiIterable<BaseConnectable>(m_multiplex_link,m_multiplex_data,m_multiplex_list);
        }

    private:
        const std::type_info & m_type;
        std::unordered_set<core::BaseDataLinkIn*> m_multiplex_link;
        std::unordered_set<core::BaseDataSignal*> m_multiplex_data;
        std::unordered_set<core::BaseDataListInput*> m_multiplex_list;
    };

    class GroupLinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
    public:

        GroupLinkOutputMultiplexor(UniqueNameContainer * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorLinkOutputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(core::BaseDataSignal * s) const override {
            return false;
        }

        void connect(core::BaseDataSignal * s) const override {}

        void disconnect(core::BaseDataSignal * s) const override {}

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {}

        core::Iterable<BaseConnectable>::AnyIterable getConnectable() override {
            return core::makeMultiIterable<BaseConnectable>();
        }

    private:
        const std::type_info & m_type;
    };

    class GroupSignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
    public:

        GroupSignalInputMultiplexor(UniqueNameContainer * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorSignalInputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(BaseSignal * s) const override {
            return false;
        }

        void connect(BaseSignal * s) const override {}

        void disconnect(BaseSignal * s) const override {}

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {}

        core::Iterable<BaseConnectable>::AnyIterable getConnectable() override {
            return core::makeMultiIterable<BaseConnectable>();
        }

    private:
        const std::type_info & m_type;
    };

    class GroupSignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
    public:

        GroupSignalOutputMultiplexor(UniqueNameContainer * owner,const char * name,const std::type_info & info)
        : BaseMultiplexorSignalOutputAccessor(owner,name)
        , m_type(info) {}

        bool canConnect(TaskInput_BaseConnectable * s) const override { return false; }

        void connect(TaskInput_BaseConnectable * s) const override {}

        void disconnect(TaskInput_BaseConnectable * s) const override {}

        const std::type_info& getOwnerTypeInfo() const override {  return m_type; }

        void add_connectable(BaseConnectable * s) {}

        core::Iterable<BaseConnectable>::AnyIterable getConnectable() override {
            return core::makeMultiIterable<BaseConnectable>();
        }

    private:
        const std::type_info & m_type;
    };

    void notify_add(BaseNode *) const override {}

    void notify_del(BaseNode *) const override {}

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    std::string getPath() const override { return getName(); }

    const std::unordered_set<std::shared_ptr<core::BaseBlockAccessor>> & getInputs() { return m_exported_inputs; }

    const std::unordered_set<std::shared_ptr<core::BaseBlockAccessor>> & getOutputs() { return m_exported_outputs; }

    void addInput(std::shared_ptr<core::BaseBlockAccessor> in) { m_exported_inputs.insert(in); }

    void addOutput(std::shared_ptr<core::BaseBlockAccessor> out) { m_exported_inputs.insert(out); }

    void delInput(std::shared_ptr<core::BaseBlockAccessor> in) { m_exported_inputs.erase(in); }

    void delOutput(std::shared_ptr<core::BaseBlockAccessor> out) { m_exported_inputs.erase(out); }

private:
    std::unordered_set<std::shared_ptr<core::BaseBlockAccessor>> m_exported_inputs;
    std::unordered_set<std::shared_ptr<core::BaseBlockAccessor>> m_exported_outputs;

};

}

