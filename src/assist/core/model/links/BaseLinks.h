#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <cmath>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>

namespace assist::core {

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseLink : public virtual Base, public virtual InternalDataOwner {
    friend class TaskNode;
public:
    typedef std::shared_ptr<BaseLink> SPtr;
    typedef std::weak_ptr<BaseLink> WPtr;

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseLinkContainer * m_owner;

        InitLink(const std::string & name, const std::string & help, BaseLinkContainer * o)
        : m_name(name),  m_help(help), m_owner(o) {}
	};

	BaseLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner) {}

	const std::string & getName() const { return m_name; }

    void setName(const char * n) { m_name = std::string(n); }

    BaseLinkContainer * getOwner() { return m_owner; }

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;
};

//share interface betwwen datalinks / signal/ listlinks
class BaseConnectableLink : public BaseLink, public DataContainerAccessor {
public:

    BaseConnectableLink(const InitLink & init)
    : BaseLink(init) {}

    virtual bool canConnect(BaseDataContainer * l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

};

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseDataLink : public BaseConnectableLink {
public:
    typedef std::shared_ptr<BaseDataLink> SPtr;
    typedef std::weak_ptr<BaseDataLink> WPtr;

    BaseDataLink(const BaseLink::InitLink & init)
    : BaseConnectableLink(init) {}

    virtual BaseDataContainer * getLinked() const = 0;

    virtual void disconnect() = 0;

    inline bool isValid() const {
        if(isConnected())
            return getLinked()->isValid();
        else
            return false;
    }

    virtual bool isConnected() const = 0;

    virtual long getNumberOfModification() const = 0;
};


class BaseDataLinkIn : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkIn> SPtr;
    typedef std::weak_ptr<BaseDataLinkIn> WPtr;

    BaseDataLinkIn(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkIn() {}

    const std::string & getName() const { return m_name; }


};

class BaseDataLinkOut : public BaseDataLink {
public:
    typedef std::shared_ptr<BaseDataLinkOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkOut> WPtr;

    BaseDataLinkOut(const BaseLink::InitLink & init)
    : BaseDataLink(init) {}

    virtual ~BaseDataLinkOut() {}
};

class BaseDataLinkInOut : public BaseDataLink, public virtual BaseDataContainer {
public:
    typedef std::shared_ptr<BaseDataLinkInOut> SPtr;
    typedef std::weak_ptr<BaseDataLinkInOut> WPtr;

    BaseDataLinkInOut(const BaseLink::InitLink & init)
    : BaseDataLink(init)
    {}

    virtual ~BaseDataLinkInOut() {}

    const std::string & getName() const { return m_name; }

    virtual bool isValid() const = 0;
};


class BaseDataListInput : public BaseConnectableLink {
public:
    typedef std::shared_ptr<BaseDataListInput> SPtr;
    typedef std::weak_ptr<BaseDataListInput> WPtr;

    BaseDataListInput(const BaseLink::InitLink & init)
    : BaseConnectableLink(init) {}

    virtual ~BaseDataListInput() {}

    virtual const std::set<BaseDataContainer*> & getLinked() const = 0;

    virtual void disconnect(BaseDataContainer * l) = 0;

    virtual bool isConnected(BaseDataContainer * l) = 0;

};


}
