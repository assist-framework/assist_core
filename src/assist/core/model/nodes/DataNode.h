#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/links/DataLinks.h>
#include <assist/core/model/links/DataOut.h>
#include <assist/core/model/nodes/BaseNode.h>

namespace assist::core {

template<class T>
class DataLinkOut;

template<class T>
class DataNode : public virtual BaseDataNode, public virtual ConnectableData<T> {
public:

    typedef std::shared_ptr<DataNode<T> > SPtr;
    typedef std::weak_ptr<DataNode<T> > WPtr;

    const char * getHelp() const override { return BaseNode::getDescription(); }

    const std::type_info& getDataTypeInfo() const override { return typeid(DataNode<T>); }

    const std::string getOwnerPath() const override { return getName(); }

    Allocator * allocator() override { return &m_deallocator; }

    void finalize() override {
        if constexpr (std::is_base_of_v<ParamsContainer, T>) {
            ParamsContainer* container = static_cast<ParamsContainer*>(&this->m_value);
            for (unsigned i = 0; i < container->getParams().size(); i++) {
                registerParam(container->getParams()[i]);
            }
        }

        core::DataEvent_Init{this} << this->getValue();
        update_validity();
    }

    core::BaseConnectable * getConnectable(const std::string & name) override {
        if (name.empty()) return this;

        for (auto it=getParams().cbegin();it!=getParams().cend();it++) if ((*it)->getName() == name) return *it;

        return NULL;
    }

    std::string getClassName() const override { return core::helper::NameDecoder::decodeClassName(typeid(T)); }

    std::string getTemplateName() const override { return core::helper::NameDecoder::decodeTemplateName(typeid(T)); }

    std::string getNamespaceName() const override { return core::helper::NameDecoder::decodeNamespaceName(typeid(T)); }

private:
    BaseDataSignal * m_link;
    const char * m_help;
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

}
