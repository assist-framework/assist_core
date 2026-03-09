#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

// template<class T>
// class DataLinkOut;

class BaseDataNode : public virtual BaseNode, public virtual BaseDataSignal {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    virtual ~BaseDataNode() {}

    virtual const std::type_info& getDataTypeInfo() const = 0;

    const char * getName() const override { return BaseNode::getName(); }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }
};

template<class T>
class DataNode : public virtual BaseDataNode, public virtual ConnectableData<T> {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }

    virtual ~DataNode() {
        destroySentinelle();
    }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    const std::type_info& getDataTypeInfo() const override { return typeid(DataNode<T>); }

    void finalize() override {
        // if constexpr (std::is_base_of_v<ParamsContainer, T>) {
        //     ParamsContainer* container = static_cast<ParamsContainer*>(&this->m_value);
        //     for (unsigned i = 0; i < container->getParams().size(); i++) {
        //         registerParam(container->getParams()[i]);
        //     }
        // }

        core::DataEvent_Init{this} << this->getValue();
        update_validity();
    }

    Iterable<BaseParams> getParams() const override {
        if constexpr (std::is_base_of_v<ParamsContainer, T>) {
            auto res = makeMultiIterable<BaseParams>();
            res.add(ParamsContainer::getParams());

            const ParamsContainer* container = static_cast<const ParamsContainer*>(&this->m_value);
            res.add(container->getParams());

            return res;
        } else {
            return ParamsContainer::getParams();
        }
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

    Iterable<core::BaseConnectable> getConnectable() const override {
        return makeMultiIterable<core::BaseConnectable>()
                .addSingle(this)
                .add(getConnectableParams());
    }

private:
    BaseDataSignal * m_link;
    const char * m_help;
};

}
