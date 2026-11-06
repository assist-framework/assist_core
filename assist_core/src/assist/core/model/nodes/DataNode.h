#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

class BaseDataNode : public virtual BaseNode, public virtual BaseDataSignal {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    ~BaseDataNode() override {}

    const char * getName() const override { return BaseNode::getName(); }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    BaseConnectableOwner * getConnectableOwner() const override { return (BaseConnectableOwner *) this; }

    virtual void init_value() = 0;
};

template<class T>
class DataNode : public virtual BaseDataNode, public virtual OwnedData<T> {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

    DataNode()
    : BaseDataNode()
    , DataValueString<T>(to_string_safe<T>())
    , OwnedData<T>()
    {}

    template<class U = T, std::enable_if_t<std::is_copy_constructible<U>::value, int> = 0>
    DataNode(const T & val)
    : BaseDataNode()
    , DataValueString<T>(to_string_safe<T>())
    , OwnedData<T>(val) {}

    Sentinelle destroySentinelle() const override { return Sentinelle(this); }
    ~DataNode() override {
        destroySentinelle();
    }

    const char * getHelp() const override { return BaseNode::getDescription(); }

    // A DataLinkOut may target this value through the left (write) socket.
    // This does not turn the owning DataNode into a linked input:
    // OwnedData<T>::canConnect() still rejects incoming source links.
    bool isInputConnectable() const override { return true; }

    Iterable<BaseParams> getParams() const override {
        if constexpr (std::is_base_of_v<ParamsContainer, T>) {
            auto res = makeMultiIterable<BaseParams>();
            res.add(ParamsContainer::getParams());

            const ParamsContainer* container = static_cast<const ParamsContainer*>(this->internal_value());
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
                .add(BaseNode::getConnectable());
    }

    void init_value() override {
        init_safe(this,this->getValue());
        this->update_validity();
    }
};

}
