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
};


class DataOption {
public:

    typedef enum {
        IN = 1<<0,
        OUT = 1<<1,
        INOUT = IN|OUT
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

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData();

    inline const std::string & getName() const {
        return m_name;
    }

    virtual void setValue( const char *) = 0;

    virtual std::string toString() const = 0;

    BaseObject * getOwner() const;

    virtual void endEdit() = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getValueTypeString() const = 0;

    virtual std::string getLinkPath() const = 0;

    void setGroup(const std::string & group) {
        m_group = group;
    }

    virtual bool isModified() const { return true; }

    virtual bool isLinked() const = 0;

    DataOption::DATA_OPTION getOption() {
        return m_option;
    }

    void setOption(DataOption::DATA_OPTION op) {
        m_option = op;
    }

    bool acceptOutput(DDGNode * out) override {
        if (m_output.find(out) != m_output.cend()) return false;
        return out->acceptInput(this);
    }

    void addOutput(DDGNode * out) override {
        if (out->acceptInput(this)) {
            m_output.insert(out);
            out->addInput(this);
        }
    }

    void delOutput(DDGNode * out) override {
        m_output.erase(out);
        out->delInput(this);
    }

    virtual void notifyEndEdit() override {
        for(auto it=m_output.begin(); it!=m_output.end(); ++it)
            (*it)->notifyEndEdit();
    }

    std::string ownerPathName(const BaseData * link) const;

protected:
    const std::string m_name;
    const std::string m_help;
    std::string m_group;
    BaseObject * m_object;
    DataOption::DATA_OPTION m_option;
    std::set<DDGNode *> m_output;

};

}
