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
class BaseLink : public virtual InternalDataOwner, public virtual ConnectableInputTask {
    friend class BaseLinkContainer;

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

    const std::string & getHelp() const override { return m_help; }

    void setLinkOwner(BaseLinkContainer * o) {
        m_owner = o;
    }

protected:
    std::string m_name;
    std::string m_help;
    BaseLinkContainer * m_owner;

    static void ReleaseLinkDestroy(BaseLink* l) {
        //This function does nothing when the shared pointer is deleted (which may happen when the link is moved to another owner)
        //The destruction of the pointer is supposed to be handeled by the component who created it
        //The shared pointer is only here to gui inspector (for instance the GUI) to know if the pointer is valid
        //until the link is registered to the component it is supoosed to be valid
        //most of the time the pointer is a class member of this component
        l->m_owner = NULL;
    }
};

//share interface betwwen datalinks / signal/ listlinks
class BaseConnectableLink : public virtual ConnectableInputTask {
public:

    void addInput(BaseConnectable * ) override;

    void addOutput(BaseConnectable * ) override;

    void delInput(BaseConnectable * ) override;

    void delOutput(BaseConnectable * ) override;

protected:
    virtual void addDataInput(BaseDataContainer * l) = 0;

    virtual void addDataOutput(BaseDataContainer * l) = 0;

    virtual void delDataInput(BaseDataContainer * l = NULL) = 0;

    virtual void delDataOutput(BaseDataContainer * l = NULL) = 0;

};





}
