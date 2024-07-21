#pragma once

#include <string>
#include <vector>
#include <set>
#include <memory>
#include <map>
#include <iostream>
#include <ostream>
#include <sstream>

namespace assist::core::helper {

class TreeElement {
    friend class CommentTreeElement;
    friend class NewLineTreeElement;
public:
    typedef std::shared_ptr<TreeElement> SPtr;
    typedef std::vector<SPtr> ChildElements;

    virtual ~TreeElement() {}

    const std::string & Value() const { return m_value; }

    const std::map<std::string,std::string> & attributes() const { return m_attributes; }

    const char * Attribute(const std::string & n) const {
        auto it = m_attributes.find(n);
        if (it != m_attributes.cend()) {
            return it->second.c_str();
        }
        return NULL;
    }

    const ChildElements & childs() const { return m_childs; }

    const SPtr findFirstChild(const std::string & value) const {
        for (auto it=m_childs.cbegin();it!=m_childs.cend();it++) {
            if ((*it)->Value() == value)
                return *it;
        }
        return NULL;
    }

    void removeChild(SPtr c) {
        for (auto it=m_childs.begin();it!=m_childs.end();it++) {
            if ((*it) == c) {
                m_childs.erase(it);
                return;
            }
        }
    }

    inline void addAttribute(const std::string & n,const std::string & v) { m_attributes[n] = v; }

    template<class T>
    inline void setAttribute(const std::string & key,const T & v) {
        std::ostringstream ss;
        ss << v;
        m_attributes[key] = ss.str();
    }

    template<class T>
    inline void getAttribute(const std::string & key,T & v) {
        if (!Attribute(key)) return;

        std::string line(Attribute(key));
        std::stringstream ss(line);
        ss >> v;
    }

    inline void insertEndChild(SPtr child) {
        m_childs.push_back(child);
        child->m_parent = m_this;
    }

    static inline TreeElement::SPtr create(const std::string & name) {
        TreeElement::SPtr res(new TreeElement(name));
        res->m_this = res;
        return res;
    }

    TreeElement::SPtr getRoot() {
        TreeElement::SPtr root = m_this.lock();
        while (auto p = root->m_parent.lock()) {
            root = p;
        }
        return root;
    }

    void setValue(const std::string & v) {
        m_value = v;
    }


private:
    std::string m_value;
    std::map<std::string,std::string> m_attributes;
    ChildElements m_childs;

    std::weak_ptr<TreeElement> m_this;
    std::weak_ptr<TreeElement> m_parent;

    TreeElement(const std::string & v)
    : m_value(v)
    , m_this(std::weak_ptr<TreeElement>())
    , m_parent(std::weak_ptr<TreeElement>())
    {}

};

template<>
inline void TreeElement::getAttribute<std::string>(const std::string & key,std::string & v) {
    if (!Attribute(key)) return;
    v = std::string(Attribute(key));
}

template<>
inline void TreeElement::setAttribute<std::string>(const std::string & key,const std::string & v) {
    m_attributes[key] = v;
}

class CommentTreeElement : public TreeElement {
public:
    static inline TreeElement::SPtr create(const std::string & name) {
        TreeElement::SPtr res(new CommentTreeElement(name));
        res->m_this = res;
        return res;
    }
private:
    CommentTreeElement(const std::string & s) : TreeElement(s) {}
};

class NewLineTreeElement : public TreeElement {
public:
    static inline TreeElement::SPtr create() {
        TreeElement::SPtr res(new NewLineTreeElement());
        res->m_this = res;
        return res;
    }
private:
    NewLineTreeElement() : TreeElement("") {}
};

class XmlLoader {
public:

    static bool load_document(TreeElement::SPtr & root, const std::string filename);

    static bool save_document(TreeElement::SPtr root, const std::string filename);

};

}
