#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <set>
#include <memory>
#include <sstream>
#include <ros2/flow/type/vector.h>

namespace ros2::flow {

class BaseObject;

class DDGNode {
public :

    virtual bool acceptOutput(DDGNode * /*out*/) = 0;

    virtual void addOutput(DDGNode * /*out*/) = 0;

    virtual void delOutput(DDGNode * /*out*/) = 0;

    virtual bool acceptInput(DDGNode * /*in*/) = 0;

    virtual void addInput(DDGNode * /*in*/) = 0;

    virtual void delInput(DDGNode * /*in*/) = 0;

    virtual void notifyEndEdit() = 0;

    virtual std::string getValueTypeString() const = 0;
};


class DataOption {
public:

    typedef enum {
        IN = 1<<0,
        OUT = 1<<1,
        INOUT = IN|OUT,
        ADVANCED = 1<<2
    } DATA_OPTION;

};

class BaseData : public DDGNode {
public:
    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        BaseObject * m_object;

        BaseInitData(const std::string & name, const std::string & help, BaseObject * o)
        : m_name(name),  m_help(help), m_object(o) {}
    };

    BaseData()
    : m_owner(NULL) {}

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData();

    inline const std::string & getName() const { return m_name; }

    virtual void setValue( const char *) = 0;

    BaseObject * getOwner() const { return m_owner; }

    virtual void endEdit() = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getLinkPath() const = 0;

    virtual bool isModified() const { return true; }

    virtual bool isLinked() const = 0;

    std::string ownerPathName(const BaseData * link) const;

    DataOption::DATA_OPTION getOption() {
        return m_option;
    }

    void setOption(DataOption::DATA_OPTION op) {
        m_option = op;
    }

    void setOwner(BaseObject * owner);

    void setName(std::string name) { m_name = name; }

    virtual void disconnect() = 0;

protected:
    BaseObject * m_owner;
    std::string m_name;
    std::string m_help;
    DataOption::DATA_OPTION m_option;

    void notify_connect(ros2::flow::BaseData * d);

    void notify_disconnect(ros2::flow::BaseData * d);
};

}
