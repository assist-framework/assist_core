#pragma once

#include <string>
#include <utility>
#include <vector>
#include <memory>
#include <unordered_set>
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

    typedef enum {
        AST_CREATED,
        AST_RESTORED,
        AST_MERGED,
        AST_MODIFIED,
    } Ast_Status;

    typedef std::shared_ptr<AstElement> SPtr;

    AstElement()
    : m_binded(NULL)
    , m_bind_type(NULL)
    , m_status(AST_CREATED)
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

    void * getBind() const { return m_binded; }

    template<class T>
    T * is() { return dynamic_cast<T*>(this); }

    template<class T>
    const T * is() const { return dynamic_cast<const T*>(this); }

    template<class T>
    T * as() {
        T * res = dynamic_cast<T*>(this);
        if (! res) {
            std::cerr << "[AST] Type mismatch: expected " << typeid(T) << ", received " << getTypeInfo() << "." << std::endl;
            assist::core::helper::BackTrace::dump(10);
        }
        return res;
    }

    template<class T>
    const T * as() const {
        const T * res = dynamic_cast<const T*>(this);
        if (! res) {
            std::cerr << "[AST] Type mismatch: expected " << typeid(T) << ", received " << getTypeInfo() << "." << std::endl;
            assist::core::helper::BackTrace::dump(10);
        }
        return res;
    }

    virtual bool equal(AstElement * e) const = 0;

    virtual SPtr clone() const = 0;

    virtual void collect_connections(std::vector<AstConnectionPtr> & ) {}

    void setStatus(Ast_Status s) { m_status = s; }

    Ast_Status getStatus() const { return m_status; }

protected:
    void * m_binded;
    const std::type_info * m_bind_type;
    Ast_Status m_status;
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
    , m_has_value(false),m_excluded(false) {}

    static SPtr create(const std::string & n) { return SPtr(new AstAttribute(n)); }

    const std::string & getName() { return m_name; }

    bool hasValue() const { return m_has_value; }
    bool isExcluded() const { return m_excluded; }
    void setExcluded(bool excluded) { m_excluded=excluded; }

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
            std::cerr << "[AST] Cannot read attribute '" << getName() << "' because it has no value." << std::endl;
            return;
        }
        std::stringstream ss(m_value);
        ss >> v;
    }

    void addConnectionPath(const AstConnectionPath & path) { m_connected_path.push_back(path); }
    void clearConnectionPaths() { m_connected_path.clear(); }

    void addRestoredConnectionPath(const AstConnectionPath & path) {
        if (std::find(m_restored_connected_path.begin(), m_restored_connected_path.end(), path)
            == m_restored_connected_path.end())
            m_restored_connected_path.push_back(path);
    }

    void setInProxyExport(const std::string & p) { m_proxy_in_name = p; }

    void setOutProxyExport(const std::string & p) { m_proxy_out_name = p; }

    const std::string & getInProxyExport() const { return m_proxy_in_name; }

    const std::string & getOutProxyExport() const { return m_proxy_out_name; }

    void setInMultiplexExport(const std::string & m) { m_multiplex_in = m; }

    void setOutMultiplexExport(const std::string & m) { m_multiplex_out = m; }

    const std::string & getInMultiplexExport() const { return m_multiplex_in; }

    const std::string & getOutMultiplexExport() const { return m_multiplex_out; }

    const std::vector<AstConnectionPath> & getConnectionPaths() const { return m_connected_path; }
    const std::vector<AstConnectionPath> & getRestoredConnectionPaths() const { return m_restored_connected_path; }

    bool hasConnection() const { return !m_connected_path.empty(); }

    bool isInProxyExport() const { return !m_proxy_in_name.empty(); }

    bool isOutProxyExport() const { return !m_proxy_out_name.empty(); }

    bool isInMultiplexExport() const { return !m_multiplex_in.empty(); }

    bool isOutMultiplexExport() const { return !m_multiplex_out.empty(); }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstAttribute>()) {
            return a->m_name == m_name &&
                   a->m_binded == m_binded;
        }
        return false;
    }

    bool same_value(AstAttribute * e) const {
        if (hasValue()) {
            if (!e->hasValue()) return false;
            if (m_value != e->m_value) return false;
        }

        if (m_connected_path.size() != e->m_connected_path.size()) return false;
        for (unsigned i=0;i<m_connected_path.size();i++) {
            if (m_connected_path[i].path_node != e->m_connected_path[i].path_node) return false;
            if (m_connected_path[i].node_attribute != e->m_connected_path[i].node_attribute) return false;
        }

        if (m_proxy_in_name != e->m_proxy_in_name) return false;
        if (m_proxy_out_name != e->m_proxy_out_name) return false;
        if (m_multiplex_in != e->m_multiplex_in) return false;
        if (m_multiplex_out != e->m_multiplex_out) return false;

        return true;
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
        res->m_excluded = m_excluded;
        res->m_value = m_value;
        res->m_connected_path = m_connected_path;
        res->m_restored_connected_path = m_restored_connected_path;
        res->m_proxy_in_name = m_proxy_in_name;
        res->m_proxy_out_name = m_proxy_out_name;
        res->m_multiplex_in = m_multiplex_in;
        res->m_multiplex_out = m_multiplex_out;

        res->m_status = m_status;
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
    bool m_excluded;
    std::string m_value;
    std::vector<AstConnectionPath> m_connected_path;
    std::vector<AstConnectionPath> m_restored_connected_path;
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
            if (attr->isExcluded()) {
                m_excluded_attributes.insert(attr->getName());
                m_attributes.erase(attr->getName());
                return;
            }
            if (m_excluded_attributes.count(attr->getName())) return;
            auto it = m_attributes.find(attr->getName());
            if (it == m_attributes.cend()) m_attributes[attr->getName()] = attr;
            else it->second->merge(attr.get());
        }
    }

    AstAttribute::SPtr getAttribute(const std::string & name) const {
        auto it = m_attributes.find(name);
        if (it == m_attributes.cend()) return NULL;
        return it->second;
    }
    bool isExcluded(const std::string & name) const { return m_excluded_attributes.count(name)!=0; }

    virtual const std::string & getClassName() const = 0;

    const std::unordered_map<std::string,AstAttribute::SPtr> & getAttributes() const { return m_attributes; }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto a : m_attributes) a.second->collect_connections(res);
    }

protected:
    std::unordered_map<std::string,AstAttribute::SPtr> m_attributes;
    std::unordered_set<std::string> m_excluded_attributes;

};

class AstSectionElement : public AstElement {
public:

    typedef std::shared_ptr<AstSectionElement> SPtr;

    AstSectionElement(const std::string & name)
    : m_section_name(name)
    , m_has_raw_text(false) {}

    static SPtr create(const std::string & name = "") { return SPtr(new AstSectionElement(name)); }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstSectionElement>()){
            return a->m_binded == m_binded &&
                   a->m_section_name == m_section_name;
        }
        return false;
    }

    void addChild(AstElementPtr e) { m_childs.push_back(e); }

    const std::vector<AstElementPtr> & getChilds() const { return m_childs; }

    AstElementPtr clone() const override {
        auto res = create(m_section_name);

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;
        res->m_section_parser = m_section_parser;
        res->m_has_raw_text = m_has_raw_text;
        res->m_raw_text = m_raw_text;

        for (auto node : m_childs)
            res->m_childs.push_back(node->clone());

        return res;
    }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto c : m_childs) c->collect_connections(res);
    }

    const std::string & getSectionName() const { return m_section_name; }

    void getSectionName(const std::string & name) { m_section_name = name; }

    void setChilds(const std::vector<AstElementPtr>& childs) { m_childs = childs; }

    const std::string & getSourceText() const { return m_raw_text; }

    void setSourceText(const std::string & str) {
        m_raw_text = str;
        m_has_raw_text = true;
    }

    const std::string & getParser() const { return m_section_parser; }

    void setParser(const std::string & str) { m_section_parser = str; }

    bool hasSourceText() const { return m_has_raw_text; }

    void add_load_callback(std::function<void(core::ContainerContext * , ast::AstSectionElement *)> f){
        m_callback_load.push_back(f);
    }

    void load(core::ContainerContext * ctx) {
        for (auto c : m_callback_load) {
            c(ctx,this);
        }
    }

private:
    std::string m_section_name;
    std::string m_section_parser;
    std::string m_raw_text;
    bool m_has_raw_text;
    std::vector<AstElementPtr> m_childs;
    std::vector<std::function<void(core::ContainerContext * , ast::AstSectionElement *)>> m_callback_load;
};

class AstNodeElement : public AstParamContainer {
public:
    typedef std::shared_ptr<AstNodeElement> SPtr;

    AstNodeElement(const std::string & c)
    : m_classname(c)
    {}

    static SPtr create(const std::string & c) { return SPtr(new AstNodeElement(c)); }

    const std::string & getClassName() const override { return m_classname; }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstNodeElement>()) {
            return a->m_classname == m_classname &&
                   // a->m_templatename == m_templatename &&
                   // a->m_namespace == m_namespace &&
                   a->m_binded == m_binded;
        }
        return false;
    }

    AstElementPtr clone() const override {
        auto res = create(m_classname);

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;
        res->m_excluded_attributes = m_excluded_attributes;

        for (auto attr : m_attributes) {
            auto attr_clone = std::dynamic_pointer_cast<AstAttribute>(attr.second->clone());
            if (attr_clone) res->m_attributes[attr.first] = attr_clone;
        }

        for (auto section : m_sections) {
            auto section_clone = std::dynamic_pointer_cast<AstSectionElement>(section->clone());
            res->m_sections.push_back(section_clone);
        }

        return res;
    }

    void addSection(AstSectionElement::SPtr e) { m_sections.push_back(e); }

    const std::vector<AstSectionElement::SPtr> & getSections() const { return m_sections; }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto a : m_attributes) a.second->collect_connections(res);
        for (auto s : m_sections) s->collect_connections(res);
    }

    void setSections(const std::vector<AstSectionElement::SPtr>& sections) {
        m_sections = sections;
    }

private:
    std::string m_classname;
    std::vector<AstSectionElement::SPtr> m_sections;
};

class AstRootElement : public AstElement {
public:

    typedef std::shared_ptr<AstRootElement> SPtr;

    static SPtr create() { return SPtr(new AstRootElement()); }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstRootElement>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    bool load_connections();

    // Free-form preamble before the first @section: in a TS scene.
    // Empty for scenes without a preamble and for other file formats.
    void setDescription(std::string description) { m_description = std::move(description); }
    const std::string& getDescription() const { return m_description; }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;
        res->m_description = m_description;
        for (auto section : m_sections) {
            auto section_clone = std::dynamic_pointer_cast<AstSectionElement>(section->clone());
            res->m_sections.push_back(section_clone);
        }

        return res;
    }

    void addSection(AstSectionElement::SPtr e) { m_sections.push_back(e); }

    const std::vector<AstSectionElement::SPtr> & getSections() const { return m_sections; }

    void collect_connections(std::vector<AstConnectionPtr> & res) override {
        for (auto s : m_sections) s->collect_connections(res);
    }

    void setSections(const std::vector<AstSectionElement::SPtr>& sections) {
        m_sections = sections;
    }

private:
    std::string m_description;
    std::vector<AstSectionElement::SPtr> m_sections;
};


class AstCommentElement : public AstElement {
public:

    typedef std::shared_ptr<AstCommentElement> SPtr;

    AstCommentElement(const std::string & c)
        : m_comment(c)
    {}

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstCommentElement>()) {
            return a->m_comment == m_comment;
        }
        return false;
    }

    static SPtr create(const std::string & c) { return SPtr(new AstCommentElement(c)); }

    AstElementPtr clone() const override {
        auto res = create(m_comment);

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        return res;
    }

    const std::string & getComment() const { return m_comment; }

private:
    std::string m_comment;

};


class AstNewLineElement : public AstElement {
public:

    typedef std::shared_ptr<AstNewLineElement> SPtr;

    bool equal(AstElement * e) const override {
        return e->is<AstNewLineElement>();
    }

    static SPtr create() { return SPtr(new AstNewLineElement()); }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;

        return res;
    }

};

class AstInternalDataElement : public AstParamContainer {
public:

    typedef std::shared_ptr<AstInternalDataElement> SPtr;

    AstInternalDataElement(const std::string & s)
    : m_class_name(s)
    {}

    static SPtr create(const std::string & s) { return SPtr(new AstInternalDataElement(s)); }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstInternalDataElement>()){
            if (a->m_class_name != m_class_name) return false;
            if (a->m_binded || m_binded) return a->m_binded == m_binded;
            return true;
        }
        return false;
    }

    AstElementPtr clone() const override {
        auto res = create(m_class_name);

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;
        res->m_excluded_attributes = m_excluded_attributes;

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

    void setChilds(const std::vector<AstInternalDataElement::SPtr>& childs) { m_childs = childs; }

    void addChild(AstInternalDataElement::SPtr node) { m_childs.push_back(node); }

protected:
    std::string m_class_name;
    std::vector<AstInternalDataElement::SPtr> m_childs;
};

class AstInternalDataContainer : public AstInternalDataElement {
public:
    typedef std::shared_ptr<AstInternalDataContainer> SPtr;

    AstInternalDataContainer()
    : AstInternalDataElement("Root")
    {}

    static SPtr create() { return SPtr(new AstInternalDataContainer()); }

    bool equal(AstElement * e) const override {
        if (auto a = e->is<AstInternalDataContainer>()){
            return a->m_binded == m_binded;
        }
        return false;
    }

    AstElementPtr clone() const override {
        auto res = create();

        res->m_status = m_status;
        res->m_binded = m_binded;
        res->m_bind_type = m_bind_type;
        res->m_class_name = m_class_name;

        for (auto node : m_childs) {
            auto node_clone = std::dynamic_pointer_cast<AstInternalDataElement>(node->clone());
            if (node_clone) res->m_childs.push_back(node_clone);
        }

        return res;
    }

};




}
