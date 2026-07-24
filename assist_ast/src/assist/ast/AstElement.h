#pragma once

#include <string>
#include <vector>
#include <memory>
#include <iostream>
#include <ostream>
#include <assist/core/model/InternalData.h>
#include <assist/core/model/Base.h>
#include <assist/core/helper/BackTrace.h>
#include <assist/core/helper/BackTrace.h>

namespace assist::ast {

class AstConnection {
public:

    AstConnection() : m_loaded(false) {}

    bool load_connection() {
        if (m_loaded) return true;
        m_error.str("");
        m_error.clear();
        m_loaded = do_load();
        return m_loaded;
    }

    virtual bool do_load()  = 0;

    virtual bool isLoaded() { return m_loaded; }

    std::stringstream & error() { return m_error;}

private:
    std::stringstream m_error;
    bool m_loaded;
};

using AstConnectionPtr = std::shared_ptr<AstConnection>;

class AstElement {
public:

    typedef std::shared_ptr<AstElement> SPtr;

    AstElement()
    : m_enable(true)
    {}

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
        if (! res) {
            std::cerr << "[AST] provided element is not a " << typeid(T) << ". Provided type is " << getTypeInfo() << std::endl;
            assist::core::helper::BackTrace::dump(5);
        }
        return res;
    }

    template<class T>
    const T * as() const {
        const T * res = dynamic_cast<const T*>(this);
        if (! res) {
            std::cerr << "[AST] provided element is not a " << typeid(T) << ". Provided type is " << getTypeInfo() << std::endl;
            assist::core::helper::BackTrace::dump(5);
        }
        return res;
    }

    virtual bool equal(AstElement * e) const = 0;

    virtual SPtr clone() const = 0;

    virtual void collect_connections(std::vector<AstConnectionPtr> & ) {}

    void disable() { m_enable = false; }

    bool isEnable() { return m_enable; }

protected:
    void * m_binded;
    const std::type_info * m_bind_type;
    bool m_enable;
};

using AstElementPtr = std::shared_ptr<AstElement>;

struct AstConnectionPath {
    std::string path_node;
    std::string node_attribute;

    bool operator==(const AstConnectionPath& other) const {
        return path_node == other.path_node &&
               node_attribute == other.node_attribute;
    }

    friend std::ostream& operator<<(std::ostream& os, const AstConnectionPath& path) {
        os << "[" << path.path_node << " | " << path.node_attribute << "]";
        return os;
    }
};

class AstAttribute : public AstElement {
public:

    typedef std::shared_ptr<AstAttribute> SPtr;

    AstAttribute(const std::string & n)
    : m_name(n)
    , m_has_value(false) {}

    static SPtr create(const std::string & n) { return SPtr(new AstAttribute(n)); }

    const std::string & getName() { return m_name; }

    bool hasValue() const { return m_has_value; }

    bool isConnected() const { return ! m_connected_path.empty(); }

    bool isInProxyExported() const { return m_proxy_in_name.size(); }

    bool isOutProxyExported() const { return m_proxy_out_name.size(); }

    const std::string & getValue() const { return m_value; }

    template<class T>
    inline void setValue(const T & v) {
        std::ostringstream ss;
        ss << v;
        m_has_value = true;
        m_value = ss.str();
    }

    template<class T>
    inline void readValue(T & v) {
        if (!hasValue()) {
            std::cerr << "[AST] Error the attribute " << getName() << " does not have any value" << std::endl;
            return;
        }
        std::stringstream ss(m_value);
        ss >> v;
    }

    void addConnectionPath(const AstConnectionPath & path) { m_connected_path.push_back(path); }

    void setInProxyExport(const std::string & p) { m_proxy_in_name = p; }

    void setOutProxyExport(const std::string & p) { m_proxy_out_name = p; }

    const std::string & getInProxyExport() const { return m_proxy_in_name; }

    const std::string & getOutProxyExport() const { return m_proxy_out_name; }

    void setInMultiplexExport(const std::string & m) { m_multiplex_in = m; }

    void setOutMultiplexExport(const std::string & m) { m_multiplex_out = m; }

    const std::string & getInMultiplexExport() const { return m_multiplex_in; }

    const std::string & getOutMultiplexExport() const { return m_multiplex_out; }

    const std::vector<AstConnectionPath> & getConnectionPaths() const { return m_connected_path; }

    bool hasConnection() const { return !m_connected_path.empty(); }

    bool isInProxyExport() const { return !m_proxy_in_name.empty(); }

    bool isOutProxyExport() const { return !m_proxy_out_name.empty(); }

    bool isInMultiplexExport() const { return !m_multiplex_in.empty(); }

    bool isOutMultiplexExport() const { return !m_multiplex_out.empty(); }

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

        for (const auto& path : attr->m_connected_path) {
            if (std::find(m_connected_path.begin(),
                          m_connected_path.end(),
                          path) == m_connected_path.end()) {
                m_connected_path.push_back(path);
            }
        }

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

        if (!attr->m_multiplex_in.empty()) {
           if (m_multiplex_in.empty()) {
               m_multiplex_in = attr->m_multiplex_in;
           } else if (m_multiplex_in != attr->m_multiplex_in) {
               std::cerr << "Warning: conflicting multiplex_in for attribute '"
                         << m_name << "': '"
                         << m_multiplex_in << "' vs '"
                         << attr->m_multiplex_in << "'\n";
           }
       }

       if (!attr->m_multiplex_out.empty()) {
           if (m_multiplex_out.empty()) {
               m_multiplex_out = attr->m_multiplex_out;
           } else if (m_multiplex_out != attr->m_multiplex_out) {
               std::cerr << "Warning: conflicting multiplex_out for attribute '"
                         << m_name << "': '"
                         << m_multiplex_out << "' vs '"
                         << attr->m_multiplex_out << "'\n";
           }
       }
    }

    AstElementPtr clone() const override {
        auto res = create(m_name);

        res->m_has_value = m_has_value;
        res->m_value = m_value;
        res->m_connected_path = m_connected_path;
        res->m_proxy_in_name = m_proxy_in_name;
        res->m_proxy_out_name = m_proxy_out_name;
        res->m_multiplex_in = m_multiplex_in;
        res->m_multiplex_out = m_multiplex_out;

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        return res;
    }

    template<class CONNECTION, class... Args>
    inline void make_connection_loading(Args&&... a) {
        m_connections_loading.push_back(AstConnectionPtr(new CONNECTION(a...)));
    }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto c : m_connections_loading) res.push_back(c);
        m_connections_loading.clear();
    }

private:
    std::string m_name;
    bool m_has_value;
    std::string m_value;
    std::vector<AstConnectionPath> m_connected_path;
    std::string m_proxy_in_name;
    std::string m_proxy_out_name;
    std::string m_multiplex_in;
    std::string m_multiplex_out;

    std::vector<AstConnectionPtr> m_connections_loading;
};

class AstParamContainer : public AstElement {
public:

    typedef std::shared_ptr<AstParamContainer> SPtr;

    void addAttribute(AstAttribute::SPtr attr) {
        if (attr) {
            auto it = m_attributes.find(attr->getName());
            if (it == m_attributes.cend()) m_attributes[attr->getName()] = attr;
            else it->second->merge(attr.get());
        }
    }

    AstAttribute::SPtr getAttribute(const std::string & name) {
        auto it = m_attributes.find(name);
        if (it == m_attributes.cend()) return NULL;
        return it->second;
    }

    virtual const std::string & getClassName() const = 0;

    const std::unordered_map<std::string,AstAttribute::SPtr> & getAttributes() const { return m_attributes; }

protected:
    std::unordered_map<std::string,AstAttribute::SPtr> m_attributes;

};


class AstNodeContainer : public AstParamContainer {
public:
    typedef std::shared_ptr<AstNodeContainer> SPtr;

    void addChild(AstElementPtr node) { m_childs.push_back(node); }

    const std::vector<AstElementPtr> & getChilds() const { return m_childs; }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto a : m_attributes) a.second->collect_connections(res);
        for (auto c : m_childs) c->collect_connections(res);
    }

    int findEquivalentChild(AstElementPtr e,const std::vector<AstElementPtr> & src) {
        for (unsigned i=0;i<src.size();i++) {
            if (e->equal(src[i].get())) return i;
        }
        return -1;
    }

    void merge_attributes(const std::unordered_map<std::string,AstAttribute::SPtr> & src) {
        for (auto a : src) {
            auto it = m_attributes.find(a.first);
            if (it == m_attributes.cend()) {
                m_attributes[it->first] = it->second;
                it->second->disable();
            }
        }
    }

    void merge_childs(const std::vector<AstElementPtr>& src) {
        std::vector<AstElementPtr> old_childs = std::move(m_childs);
        std::vector<AstElementPtr> remaining = src;

        m_childs.clear();

        for (auto& child : old_childs) {
            int i = findEquivalentChild(child, remaining);

            if (i == -1) m_childs.push_back(child);
            else {
                for (int j = 0; j < i; ++j) {
                    m_childs.push_back(remaining[j]);
                    remaining[j]->disable();
                }

                // if ()
                // merge(child,remaining[i]);
                m_childs.push_back(child);
                remaining.erase(remaining.begin(), remaining.begin() + i + 1);
            }
        }

        for (auto& child : remaining) {
            m_childs.push_back(child);
            child->disable();
        }
    }

protected:
    std::vector<AstElementPtr> m_childs;
};

class AstNodeElement : public AstNodeContainer {
public:
    typedef std::shared_ptr<AstNodeElement> SPtr;

    AstNodeElement(const std::string & c,const std::string t,const std::string n)
        : m_classname(c)
        , m_templatename(t)
        , m_namespace(n)
    {}

    static SPtr create(const std::string & c,const std::string t,const std::string n) { return SPtr(new AstNodeElement(c,t,n)); }

    const std::string & getClassName() const override { return m_classname; }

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

    // void make_incremental(const AstElement* e) override {
    //     auto node = e->as<AstNodeElement>();
    //     make_attribute_incremental(node->getAttributes());
    //     make_children_incremental(node->getChilds());
    // }

    AstElementPtr clone() const override {
        auto res = create(m_classname,m_templatename,m_namespace);

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        for (auto attr : m_attributes) {
            auto attr_clone = std::dynamic_pointer_cast<AstAttribute>(attr.second->clone());
            if (attr_clone) res->m_attributes[attr.first] = attr_clone;
        }

        for (auto node : m_childs) {
            res->m_childs.push_back(node->clone());
        }

        return res;
    }


private:
    std::string m_classname;
    std::string m_templatename;
    std::string m_namespace;

};

class AstRootElement : public AstNodeContainer {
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

    void make_incremental(const AstElement* e) {
        auto clone = e->clone();
        auto clone_root = clone->as<AstRootElement>();
        merge_attributes(clone_root->getAttributes());
        merge_childs(clone_root->getChilds());
    }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        for (auto attr : m_attributes) {
            auto attr_clone = std::dynamic_pointer_cast<AstAttribute>(attr.second->clone());
            if (attr_clone) res->m_attributes[attr.first] = attr_clone;
        }

        for (auto node : m_childs)
            res->m_childs.push_back(node->clone());

        return res;
    }

private:
    std::vector<std::string> m_plugins;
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

    AstElementPtr clone() const override {
        auto res = create(m_comment);

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        return res;
    }

    const std::string & getComment() { return m_comment; }

private:
    std::string m_comment;

};

class AstInternalDataElement : public AstParamContainer {
public:

    typedef std::shared_ptr<AstInternalDataElement> SPtr;

    AstInternalDataElement(const std::string & s)
    : m_class_name(s)
    {}

    static SPtr create(const std::string & s) { return SPtr(new AstInternalDataElement(s)); }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstInternalDataElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    AstElementPtr clone() const override {
        auto res = create(m_class_name);

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        for (auto attr : m_attributes) {
            auto attr_clone = std::dynamic_pointer_cast<AstAttribute>(attr.second->clone());
            if (attr_clone) res->m_attributes[attr.first] = attr_clone;
        }

        for (auto node : m_childs) {
            auto node_clone = std::dynamic_pointer_cast<AstInternalDataElement>(node->clone());
            if (node_clone) res->m_childs.push_back(node_clone);
        }

        return res;
    }

    const std::string & getClassName() const override { return m_class_name; }

    const std::vector<AstInternalDataElement::SPtr> & getChilds() const { return m_childs; }

    void addChild(AstInternalDataElement::SPtr node) { m_childs.push_back(node); }

private:
    std::string m_class_name;
    std::vector<AstInternalDataElement::SPtr> m_childs;
};

class AstInternalDataContainer : public AstElement {
public:
    typedef std::shared_ptr<AstInternalDataContainer> SPtr;

    static SPtr create() { return SPtr(new AstInternalDataContainer()); }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstInternalDataContainer>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    void addChild(AstInternalDataElement::SPtr e) { m_childs.push_back(e); }

    const std::vector<AstInternalDataElement::SPtr> & getChilds() { return m_childs; }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        for (auto node : m_childs) {
            auto node_clone = std::dynamic_pointer_cast<AstInternalDataElement>(node->clone());
            if (node_clone) res->m_childs.push_back(node_clone);
        }

        return res;
    }

private:
    std::vector<AstInternalDataElement::SPtr> m_childs;


};


class AstSectionElement : public AstNodeContainer {
public:

    typedef std::shared_ptr<AstSectionElement> SPtr;

    AstSectionElement(const std::string & n)
    : m_section_name(n) {}

    static SPtr create(const std::string & section = "") { return SPtr(new AstSectionElement(section)); }

    const std::string & getClassName() const override {
        static std::string s_root("SectionAST");
        return s_root;
    }

    bool equal(AstElement * e) const override {
        if (auto a = e->as<AstSectionElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    void addChild(AstElementPtr e) { m_childs.push_back(e); }

    const std::vector<AstElementPtr> & getChilds() { return m_childs; }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_enable = m_enable;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        for (auto node : m_childs)
            res->m_childs.push_back(node->clone());

        return res;
    }

    const std::string & getSection() const { return m_section_name; }

private:
    std::string m_section_name;
    std::vector<AstElementPtr> m_childs;
};

}
