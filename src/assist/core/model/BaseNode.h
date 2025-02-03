#pragma once

#include <assist/core/model/Base.h>
#include <assist/core/model/LocalTask.h>
#include <assist/core/model/links/BaseLinks.h>

namespace assist::core {

/// This is the main class for objects in the graph
/// Nodes can have params but we still do not differentiate between datanode and tasknode
///
class BaseNode : public virtual InternalDataOwner, public ParametricObject {
    friend class ObjectFactory;
    friend class Context;

public:
    typedef std::shared_ptr<BaseNode> SPtr;
    typedef std::weak_ptr<BaseNode> WPtr;

    BaseNode();

    virtual ~BaseNode() {}

    virtual void setName(const std::string & name) = 0;

    virtual const std::string & getName() const = 0;

    inline std::string getClassName() const { return m_className; }

    inline std::string getTemplateName() const { return m_templateName; }

    inline std::string getNamespaceName() const { return m_namespaceName; }

    virtual InternalDataContainer & internalData() = 0;

    virtual void load_object(core::helper::TreeElement::SPtr node) = 0;

    virtual void save_object(core::helper::TreeElement::SPtr node) = 0;

    virtual void init() {} //Called after the scene is completely loaded (before the view)

    size_t getId() const { return m_id; }

    size_t getGroupId() const { return m_group_id; }

    virtual void setGroup(size_t g) { m_group_id = g; }

    virtual void clearGroup() { setGroup(0); }

    virtual BaseConnectable * getConnectable(const std::string & name, const std::string & type) = 0;

    static unsigned getNbCreatedNodes();

    virtual bool canCast(const std::type_info & dst) const {
        return core::helper::AbiCast::can_dynamic_cast(getTypeInfo(),dst);
    }

    virtual void * cast(const std::type_info & dst) {
        return core::helper::AbiCast::abi_dynamic_cast(this,typeid(BaseNode),dst);
    }

protected:
    std::string m_className;
    std::string m_templateName;
    std::string m_namespaceName;

private:
    size_t m_id;
    size_t m_group_id;

    virtual void setup() = 0;


};

class BaseDataNode : public BaseNode, public BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataNode> SPtr;
    typedef std::weak_ptr<BaseDataNode> WPtr;

    virtual ~BaseDataNode() {}

    virtual InternalDataContainer & internalData() = 0;

    virtual bool saveValue() = 0;

    virtual void setSaveValue(bool) = 0;

    virtual const std::string & getName() const = 0;

    size_t getId() { return BaseNode::getId(); }


};


class BaseDataSignalNode : public BaseNode, public virtual BaseDataContainer, public BaseLinkContainer {
public:
    typedef std::shared_ptr<BaseDataSignalNode> SPtr;
    typedef std::weak_ptr<BaseDataSignalNode> WPtr;

    virtual ~BaseDataSignalNode() {}

    virtual InternalDataContainer & internalData() = 0;

    virtual const std::string & getName() const = 0;

    virtual BaseSignalIn::WPtr getSignal() = 0;
};



template<bool T>
class InitParametric;


template<>
class InitParametric<false> {
public:
    template<class T>
    static void inline init(const DataEvent_Create & ,T *) {}
};

template<>
class InitParametric<true> {
public:
    template<class T>
    static void inline init(const DataEvent_Create & init,T * v) {
        if (ParametricContainer * po = dynamic_cast<ParametricContainer*>(v)) {
            //Cannot use a reference here because "setOwner" delete its pointer from the set when unregistering from the original owner, invalidating the iterator.
            const std::set<BaseParameter::SPtr>  params = po->getParams(); // the params will be unregistered. We need to copy since we have to loop on it
            for (auto it=params.cbegin();it!=params.cend();++it)
                (*it)->setOwner(init.getOwner());
        } else {
            std::cerr << "Cannot cast the data as a Parametric Container " << std::endl;
        }
    }
};

template<class T>
inline void operator<<(const DataEvent_Create & init,T & v) {
    InitParametric<std::is_base_of<ParametricContainer,T>::value>::init(init,&v);
}


}
