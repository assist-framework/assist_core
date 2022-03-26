#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <set>
#include <memory>
#include <sstream>
#include <vector>
#include <sofa/core/objectmodel/Base.h>

namespace std {

/// Read from an input stream
inline std::istream& operator >> ( std::istream& in, std::string & v )
{
    while (std::getline(in, v));
    return in;
}

/// Read from an input stream
template<class T>
inline std::istream& operator >> ( std::istream& in, std::vector<T> & v )
{
    for (unsigned i=0;i<v.size();i++) in >> v[i];
    return in;
}

/// Write to an output stream
template<class T>
inline std::ostream& operator << ( std::ostream& out, const std::vector<T> & v )
{
    for (unsigned i=0;i<v.size();i++) out << v[i] << " ";
    return out;
}

}


namespace sofa {

namespace core {

namespace objectmodel {

class DDGNode {
public :

    virtual bool canAddOutputs(DDGNode * out) {
        if (m_output.find(out) != m_output.cend()) return false;
        return out->acceptInput(this);
    }

    virtual void addOutput(DDGNode * out) {
        if (out->acceptInput(this)) {
            m_output.insert(out);
            out->addInput(this);
        }
    }

    virtual void delOutput(DDGNode * out) {
        m_output.erase(out);
        out->delInput(this);
    }

    virtual void notifyEndEdit() {
        for(auto it=m_output.begin(); it!=m_output.end(); ++it)
            (*it)->notifyEndEdit();
    }

protected:
    std::set<DDGNode *> m_output;

    virtual bool acceptInput(DDGNode * /*in*/) = 0;

    virtual void addInput(DDGNode * /*in*/) = 0;

    virtual void delInput(DDGNode * /*in*/) = 0;
};

class BaseObject;

typedef enum {
    IN = 1<<0,
    OUT = 1<<1,
    INOUT = IN|OUT
} DataOption;

class BaseData : public DDGNode {
public:
    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        DataOption m_option;
        core::objectmodel::BaseObject * m_object;

        BaseInitData(const std::string & name, const DataOption op, const std::string & help, core::objectmodel::BaseObject * o)
        : m_name(name),  m_help(help), m_option(op), m_object(o) {}
    };

    BaseData(const BaseInitData & init)
    : BaseData(init.m_name, init.m_option, init.m_help, init.m_object) {}

    BaseData(const std::string & name, DataOption op, const std::string & help, BaseObject * o);

    virtual ~BaseData();

    inline const std::string & getName() const {
        return m_name;
    }

    virtual void setValue( const char *) = 0;

    virtual std::string toString() const = 0;

    Base * getOwner() const;

    virtual void endEdit() = 0;

    virtual std::string getValueString() const = 0;

    virtual std::string getValueTypeString() const = 0;

    virtual std::string getLinkPath() const = 0;

    void setGroup(const std::string & group) {
        m_group = group;
    }

    virtual bool isModified() const { return true; }

    virtual bool isLinked() const = 0;

    virtual bool isChildValid(BaseData * child) {
        return child->acceptInput(this);
    }

    bool canAddOutputs(DDGNode * out) override {
        if (! (m_option&OUT)) return false;
        return DDGNode::canAddOutputs(out);
    }

    DataOption getOption() {
        return m_option;
    }

protected:
    const std::string m_name;
    const std::string m_help;
    std::string m_group;
    BaseObject * m_object;
    DataOption m_option;
};

}

}

}
