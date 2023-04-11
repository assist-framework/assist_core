#pragma once

#include <set>
#include <map>
#include <string>
#include <iostream>
#include <typeinfo>
#include <limits>
#include <math.h>
#include <iostream>
#include <sstream>
#include <vector>
#include <functional>
#include <memory>

#include <assist/core/model/DataNode.h>

namespace assist::core {



class TaskNode;

class BaseDataLinkIn;
class BaseDataLinkOut;
class BaseDataLinkInOut;

class SignalIn;
class SignalOut;

/// Base class for links
/// Note that a DataNodes do not have internal pointers to BaseDataLink
/// Instead they know which link they have to notify to warn they have been modified
class BaseLink : public virtual Base {
public:

    class InitLink {
    public:
        const std::string m_name;
        const std::string m_help;
        TaskNode * m_owner;

        InitLink(const std::string & name, const std::string & help, TaskNode * o)
        : m_name(name),  m_help(help), m_owner(o) {}

        void registerInputLink(BaseDataLinkIn * l) const;

        void registerOutputLink(BaseDataLinkOut * l) const;

        void registerInOutputLink(BaseDataLinkInOut * l) const;

		void registerSignalIn(SignalIn * l) const;

		void registerSignalOut(SignalOut * l) const;

	};

	BaseLink(const InitLink & init)
    : m_name(init.m_name)
    , m_help(init.m_help)
    , m_owner(init.m_owner)
    {}

    virtual ~BaseLink() = default;

    const std::string & getName() const { return m_name; }

    TaskNode*  getOwner() { return m_owner; }

    inline InternalDataContainer & internalData() { return m_internalData; }


protected:
    std::string m_name;
    std::string m_help;
    TaskNode * m_owner;

    InternalDataContainer m_internalData;
};




}
