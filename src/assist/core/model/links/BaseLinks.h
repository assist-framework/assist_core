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

#include <assist/core/model/Base.h>
#include <assist/core/model/InternalData.h>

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
class BaseConnectableLink : public BaseLink, public DataTaskInstaller {
public:

    BaseConnectableLink(const InitLink & init)
    : BaseLink(init) {}

    virtual bool canConnect(const std::type_info & l) = 0;

    virtual void connect(BaseDataContainer * l) = 0;

    virtual void disconnect(BaseDataContainer * l = NULL) = 0;

    virtual void save_connection(core::helper::TreeElement::SPtr root) = 0;

    virtual bool load_connection(core::helper::TreeElement::SPtr connection) = 0;
};





}
