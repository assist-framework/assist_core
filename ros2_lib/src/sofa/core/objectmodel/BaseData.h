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

    virtual void addOutput(DDGNode * out) {
        if (out->setLink(this)) {
            m_output.insert(out);
        }
    }

    virtual void delOutput(DDGNode * out) {
        m_output.erase(out);
        out->delLink();
    }


    std::set<DDGNode *> & getOutputs() {
        return m_output;
    }

    virtual void setDirty() {
        for(auto it=m_output.begin(); it!=m_output.end(); ++it) {
            (*it)->setDirty();
        }
    }

    virtual void notifyEndEdit() {
        for(auto it=m_output.begin(); it!=m_output.end(); ++it)
            (*it)->notifyEndEdit();
    }

protected:
    std::set<DDGNode *> m_output;

    virtual bool setLink(DDGNode * /*in*/) = 0;

    virtual void delLink() = 0;
};

class BaseObject;

class BaseData : public DDGNode {
public:
    class BaseInitData {
    public:
        const std::string m_name;
        const std::string m_help;
        core::objectmodel::BaseObject * m_object;

        BaseInitData(const std::string & name, const std::string & help, core::objectmodel::BaseObject * o) : m_name(name),  m_help(help), m_object(o) {}
    };

    BaseData(const BaseInitData & init) : BaseData(init.m_name, init.m_help, init.m_object) {}

    BaseData(const std::string & name, const std::string & help, BaseObject * o);

    virtual ~BaseData();

    inline const std::string & getName() const {
        return m_name;
    }

    virtual void setValue( const char *) = 0;

    virtual std::string toString() const = 0;

    Base * getOwner() const;

    virtual void endEdit() = 0;

    virtual void virtualEndEdit() {
        endEdit();
    }

    virtual std::string getValueString() const = 0;

    virtual std::string getValueTypeString() const = 0;

    virtual std::string getLinkPath() const = 0;

//    virtual const char * getWidget() = 0;

//    virtual void setWidget(const char * widgetName) = 0;

    virtual bool validParent(BaseData * data_link) = 0;

    void setGroup(const std::string & group) {
        m_group = group;
    }

    virtual bool isModified() const { return true; }

    virtual const void * getValueVoidPtr() = 0;

    virtual bool isLinked() const = 0;

    virtual bool hasParent() = 0;

    virtual bool isChildValid(BaseData * child) {
        return child->validParent(this);
    }

protected:
    const std::string m_name;
    const std::string m_help;
    std::string m_group;
    BaseObject * m_object;

};

template<class Type>
class LinkTraitsPtrCasts
{
public:
    static sofa::core::objectmodel::Base* getBase(sofa::core::objectmodel::Base* b) { return b; }
    static sofa::core::objectmodel::Base* getBase(sofa::core::objectmodel::BaseData* d) { return d->getOwner(); }
    static sofa::core::objectmodel::BaseData* getData(sofa::core::objectmodel::Base* /*b*/) { return nullptr; }
    static sofa::core::objectmodel::BaseData* getData(sofa::core::objectmodel::BaseData* d) { return d; }
};

}

}

}
