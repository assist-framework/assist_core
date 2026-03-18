#pragma once

#include <assist/core/model/nodes/BlockNode.h>
#include <assist/core/model/links/ProxyLink.h>

namespace assist::core {

class GroupNode : public virtual BaseNode, public virtual BaseNodeContext {
public:

    class GroupLinkInputMultiplexor : public BaseMultiplexorLinkInputAccessor {
    public:

        GroupLinkInputMultiplexor(BaseNodeContext * owner,const char * name)
        : BaseMultiplexorLinkInputAccessor(owner,name)
        {}

        bool canConnect(core::BaseDataSignal * s) const override {
            // for (auto l : m_multiplex_link)
            //     if (! l->canConnect(s)) return false;
            // for (auto l : m_multiplex_data)
            //     if (! l->canConnect(s)) return false;
            // for (auto l : m_multiplex_list)
            //     if (! l->canConnect(s)) return false;
            return false;
        }

        void connect(core::BaseDataSignal * s) const override {
            // for (auto l : m_multiplex_link) l->connect(s);
            // for (auto l : m_multiplex_data) l->connect(s);
            // for (auto l : m_multiplex_list) l->connect(s);
        }

        void disconnect(core::BaseDataSignal * s) const override {
            // for (auto l : m_multiplex_link) l->disconnect(s);
            // for (auto l : m_multiplex_data) l->disconnect(s);
            // for (auto l : m_multiplex_list) l->disconnect(s);
        }


        bool canMultiplex(BaseDataSignal * s) const {
            return true;
        }

        bool isMultiplexed(BaseDataSignal * s) const {
            return false;
        }

        void addMultiplex(BaseDataSignal * s) const {

        }

        void delMultiplex(BaseDataSignal * s) const {

        }

        bool canMultiplex(BaseDataLinkIn* s) const {
            // if (s->getConnectableOwner()->getContainerContext() != getConnectableOwner()->getContainerContext()) return false;

            return true;
        }

        bool isMultiplexed(BaseDataLinkIn* s) const {
            auto prox = getNodeContext()->findExportedAsInput(s);
            if (prox == NULL) return false;
            return prox->isMultiplex();
        }

        void addMultiplex(BaseDataLinkIn* s) const {
            auto prox = getNodeContext()->findExportedAsInput(s);
            if (!prox) {
                if (! s->exportInput(getNodeContext())) return;
            }

            prox->setMultiplex(this);
        }

        void delMultiplex(BaseDataLinkIn* s) const {

        }

        bool canMultiplex(BaseDataListInput* s) const {
            return true;
        }

        bool isMultiplexed(BaseDataListInput* s) const {
            return true;
        }

        void addMultiplex(BaseDataListInput* s) const {

        }

        void delMultiplex(BaseDataListInput* s) const {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

        bool canExportInput() const { return true; }

        bool canExportOutput() const { return false; }

    private:
        std::unordered_set<core::InputProxy*> m_multiplex_proxies;
    };

    class GroupLinkOutputMultiplexor : public BaseMultiplexorLinkOutputAccessor {
    public:

        GroupLinkOutputMultiplexor(BaseNodeContext * owner,const char * name)
        : BaseMultiplexorLinkOutputAccessor(owner,name)
        {}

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


        bool canMultiplex(BaseDataLinkOut * s) const override {
            return false;
        }

        bool isMultiplexed(BaseDataLinkOut * s) const override {
            return false;
        }

        void addMultiplex(BaseDataLinkOut * s) const override {

        }

        void delMultiplex(BaseDataLinkOut * s) const override {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

        bool canExportInput() const { return false; }

        bool canExportOutput() const { return true; }


    private:
        std::unordered_set<core::BaseDataLinkOut*> m_multiplex_link;
    };

    class GroupSignalInputMultiplexor : public BaseMultiplexorSignalInputAccessor {
    public:

        GroupSignalInputMultiplexor(BaseNodeContext * owner,const char * name)
        : BaseMultiplexorSignalInputAccessor(owner,name)
        {}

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

        bool canMultiplex(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        bool isMultiplexed(TaskInput_BaseConnectable * s) const override {
            return false;
        }

        void addMultiplex(TaskInput_BaseConnectable * s) const override {

        }

        void delMultiplex(TaskInput_BaseConnectable * s) const override {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this);; }

        bool canExportInput() const { return true; }

        bool canExportOutput() const { return false; }


    private:
        std::unordered_set<TaskInput_BaseConnectable *> m_multiplex_signal;
        std::unordered_set<TaskInput_OnAnySignal::Policy *> m_multiplex_any_signal;
    };

    class GroupSignalOutputMultiplexor : public BaseMultiplexorSignalOutputAccessor {
    public:

        GroupSignalOutputMultiplexor(BaseNodeContext * owner,const char * name)
        : BaseMultiplexorSignalOutputAccessor(owner,name)
        {}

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

        bool canMultiplex(BaseSignalOut * s) const override {
            return false;
        }

        bool isMultiplexed(BaseSignalOut * s) const override {
            return false;
        }

        void addMultiplex(BaseSignalOut * s) const override {

        }

        void delMultiplex(BaseSignalOut * s) const override {

        }

        const std::type_info& getOwnerTypeInfo() const override {  return typeid(*this); }

        bool canExportInput() const { return false; }

        bool canExportOutput() const { return true; }


    private:
        std::unordered_set<BaseSignalOut*> m_multiplex_signal;
    };

    const std::type_info& getTypeInfo() const override { return typeid(*this); }

    const char * getName() const override { return BaseNode::getName();}

    ContainerContext * getParent() const override { return m_context; }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .add(getConnectableParams())
                .addTransform(m_proxy_input,[](const std::shared_ptr<InputProxy> & in) { return in->getConnectable(); })
                .addTransform(m_proxy_output,[](const std::shared_ptr<OutputProxy> & out) { return out->getConnectable(); })
                ;
                // .addContainer(m_exported_inputs)
                // .addContainer(m_exported_outputs);
    }

    bool canDynamicExport() override {
        return true;
    }

    virtual Iterable<Connection> getConnections() const {
        auto res = makeMultiIterable<Connection>();

        std::vector<Connection> connections;
        for (auto c : getConnectableParams()) {
            for (auto c_to : c->connectedTo()) {
                connections.push_back({c,c_to});
            }
        }

        // //search through proxies only since all external connections must be exposed there
        // for (auto in : m_proxy_input) {
        //    auto c = in->getConnectable();
        //    for (auto c_to : c->connectedTo()) {
        //        if (c_to->getConnectableOwner()->getContainerContext()->isParent(this)) continue;
        //        connections.push_back({c,c_to});
        //    }
        // }

        // //search through proxies only since all external connections must be exposed there
        // for (auto in : m_proxy_output) {
        //    auto c = in->getConnectable();
        //    for (auto c_to : c->connectedTo()) {
        //        if (c_to->getConnectableOwner()->getContainerContext()->isParent(this)) continue;
        //        connections.push_back({c,c_to});
        //    }
        // }

        if (!connections.empty())
            res.addContainer(std::move(connections));

        for (auto n : getNodes()) {
            auto it_child = n->getConnections();
            if (! it_child.empty()) res.add(std::move(it_child));
        }

        return res;
    }

    void init() override {
        for (auto n : getNodes()) {
            n->init();
        }
    }



};

}

