#pragma once

#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <ostream>
#include <sstream>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/BackTrace.h>

namespace assist::ast {

class AstElement {
public:
    virtual ~AstElement() {}

    const std::type_info & getTypeInfo() const { return typeid(*this); }

    template<class T>
    inline void bind(T * b) {
        if (m_binded != NULL) {
            if (m_binded == b) return;

            // std::cerr << "[AST] Warning : " << Value() << " is already binded in " << getParent()->Value() << std::endl;
            // core::helper::BackTrace::dump();
        }

        m_binded = b;
        m_bind_type = &typeid(T);
    }

    void * getBind() { return m_binded; }

    template<class T>
    T * is() { return dynamic_cast<T*>(this); }

    template<class T>
    const T * is() const { return dynamic_cast<const T*>(this); }

    template<class T>
    T * as() {
        T * res = dynamic_cast<T*>(this);
        if (! res) std::cerr << "[AST] provided element is not a " << typeid(T) << ". Provided type is " << getTypeInfo() << std::endl;
        return res;
    }

    template<class T>
    const T * as() const {
        const T * res = dynamic_cast<const T*>(this);
        if (! res) std::cerr << "[AST] provided element is not a " << typeid(T) << ". Provided type is " << getTypeInfo() << std::endl;
        return res;
    }

    virtual bool equal(AstElement * e) const = 0;

protected:
    void * m_binded;
    const std::type_info * m_bind_type;
};

using AstElementPtr = std::shared_ptr<AstElement>;

class AstAttribute : public AstElement {
public:

    AstAttribute(const std::string & n)
    : m_name(n)
    , m_has_value(false) {}

    typedef std::shared_ptr<AstAttribute> SPtr;

    static SPtr create(const std::string & n) { return SPtr(new AstAttribute(n)); }

    const std::string & name() { return m_name; }

    bool hasValue() const { return m_has_value; }

    bool isConnected() const { return ! m_connected_path.empty(); }

    bool isInProxyExported() const { return m_proxy_in_name.size(); }

    bool isOutProxyExported() const { return m_proxy_out_name.size(); }

    const std::string & getValue() const { return m_value; }

    void setValue(const std::string & str) {
        m_has_value = true;
        m_value = str;
    }

    void addConnectionPath(const std::string & path) { m_connected_path.insert(path); }

    void setInProxyExport(const std::string & p) { m_proxy_in_name = p; }

    void setOutProxyExport(const std::string & p) { m_proxy_out_name = p; }

    const std::string & getInProxyExport() { return m_proxy_in_name; }

    const std::string & getOutProxyExport() { return m_proxy_out_name; }

    void addInMultiplexExport(const std::string & m) { m_multiplex_in.insert(m); }

    void addOutMultiplexExport(const std::string & m) { m_multiplex_out.insert(m); }

    const std::unordered_set<std::string> & getInMultiplexExport() const { return m_multiplex_in; }

    const std::unordered_set<std::string> & getOutMultiplexExport() const { return m_multiplex_out; }

    const std::unordered_set<std::string> & getConnectionPaths() const { return m_connected_path; }

    bool hasConnection() const { return !m_connected_path.empty(); }

    bool hasInProxyExport() const { return !m_proxy_in_name.empty(); }

    bool hasOutProxyExport() const { return !m_proxy_out_name.empty(); }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstAttribute>()) {
            return a->m_name == m_name &&
                   a->m_binded == m_binded;
        }
        return false;
    }

    void merge(const AstAttribute* attr) {
        if (!attr) return;

        if (attr->m_has_value) {
            if (!m_has_value) {
                m_has_value = true;
                m_value = attr->m_value;
            } else if (m_value != attr->m_value) {
                std::cerr << "Warning: conflicting values for attribute '"
                          << m_name << "': '"
                          << m_value << "' vs '"
                          << attr->m_value << "'\n";
            }
        }

        m_connected_path.insert(attr->m_connected_path.begin(),
                                attr->m_connected_path.end());

        if (!attr->m_proxy_in_name.empty()) {
            if (m_proxy_in_name.empty()) {
                m_proxy_in_name = attr->m_proxy_in_name;
            } else if (m_proxy_in_name != attr->m_proxy_in_name) {
                std::cerr << "Warning: conflicting proxy_in for attribute '"
                          << m_name << "': '"
                          << m_proxy_in_name << "' vs '"
                          << attr->m_proxy_in_name << "'\n";
            }
        }

        if (!attr->m_proxy_out_name.empty()) {
            if (m_proxy_out_name.empty()) {
                m_proxy_out_name = attr->m_proxy_out_name;
            } else if (m_proxy_out_name != attr->m_proxy_out_name) {
                std::cerr << "Warning: conflicting proxy_out for attribute '"
                          << m_name << "': '"
                          << m_proxy_out_name << "' vs '"
                          << attr->m_proxy_out_name << "'\n";
            }
        }

        m_multiplex_in.insert(attr->m_multiplex_in.begin(),
                              attr->m_multiplex_in.end());

        m_multiplex_out.insert(attr->m_multiplex_out.begin(),
                               attr->m_multiplex_out.end());
    }

private:
    std::string m_name;
    bool m_has_value;
    std::string m_value;
    std::unordered_set<std::string> m_connected_path;
    std::string m_proxy_in_name;
    std::string m_proxy_out_name;
    std::unordered_set<std::string> m_multiplex_in;
    std::unordered_set<std::string> m_multiplex_out;
};

class AstParamContainer : public AstElement {
public:

    typedef std::shared_ptr<AstParamContainer> SPtr;

    void addAttribute(AstAttribute::SPtr attr) {
        if (attr) {
            auto it = m_attributes.find(attr->name());
            if (it == m_attributes.cend()) m_attributes[attr->name()] = attr;
            else it->second->merge(attr.get());
        }
    }

    AstAttribute::SPtr getAttribute(const std::string & name) {
        auto it = m_attributes.find(name);
        if (it == m_attributes.cend()) return NULL;
        return it->second;
    }

    virtual const std::string & getClassName() const = 0;

    const std::unordered_map<std::string,AstAttribute::SPtr> & getAttributes() { return m_attributes; }

    void addChild(AstElementPtr node) { m_childs.push_back(node); }

    const std::vector<AstElementPtr> & getChilds() { return m_childs; }

private:
    std::unordered_map<std::string,AstAttribute::SPtr> m_attributes;
    std::vector<AstElementPtr> m_childs;
};

class AstCommentElement : public AstElement {
public:

    typedef std::shared_ptr<AstCommentElement> SPtr;

    AstCommentElement(const std::string & c)
    : m_comment(c)
    {}

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstCommentElement>()) {
            return a->m_comment == m_comment;
        }
        return false;
    }

    static SPtr create(const std::string & c) { return SPtr(new AstCommentElement(c)); }

private:
    std::string m_comment;

};

class AstNodeElement : public AstParamContainer {
public:

    typedef std::shared_ptr<AstNodeElement> SPtr;

    AstNodeElement(const std::string & c,const std::string t,const std::string n)
        : m_classname(c)
        , m_templatename(t)
        , m_namespace(n)
    {}

    static SPtr create(const std::string & c,const std::string t,const std::string n) { return SPtr(new AstNodeElement(c,t,n)); }

    const std::string & getClassName() const { return m_classname; }

    const std::string & getTemplateName() const { return m_templatename; }

    const std::string & getNamespaceName() const { return m_namespace; }

    void setTemplalte(const std::string & t) { m_templatename = t; }
    void setNamespace(const std::string & n) { m_namespace = n; }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstNodeElement>()) {
            return a->m_classname == m_classname &&
                   a->m_templatename == m_templatename &&
                   a->m_namespace == m_namespace &&
                   a->m_binded == m_binded;
        }
        return false;
    }

private:
    std::string m_classname;
    std::string m_templatename;
    std::string m_namespace;
};

class AstRootElement : public AstParamContainer {
public:

    typedef std::shared_ptr<AstRootElement> SPtr;

    static SPtr create() { return SPtr(new AstRootElement()); }

    void addPlugin(const std::string & p) { m_plugins.push_back(p); }

    const std::vector<std::string> & getPlugins() { return m_plugins; }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstRootElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    bool load_connections();

    const std::string & getClassName() const override {
        static std::string s_root("RootAST");
        return s_root;
    }

private:
    std::vector<std::string> m_plugins;
};


class AstInternalDataElement : public AstElement {
public:

    typedef std::shared_ptr<AstInternalDataElement> SPtr;

    static SPtr create() { return SPtr(new AstInternalDataElement()); }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstInternalDataElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

};


class AstSectionElement : public AstElement {
public:

    typedef std::shared_ptr<AstSectionElement> SPtr;

    static SPtr create() { return SPtr(new AstSectionElement()); }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstSectionElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    void addChild(AstElementPtr e) { m_childs.push_back(e); }

    const std::vector<AstElementPtr> & getChilds() { return m_childs; }

private:
    std::vector<AstElementPtr> m_childs;
};

}
