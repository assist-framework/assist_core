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

    void validate_node() override {
        update_validity();
    }

private:
    BaseDataSignal * m_link;
    const char * m_help;
    Allocator m_deallocator; //must be define at the end of the child class so that it will be called first during the delete
};

}
