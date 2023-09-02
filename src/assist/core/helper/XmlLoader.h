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
public:
    typedef std::shared_ptr<TreeElement> SPtr;
    typedef std::vector<SPtr> ChildElements;

    TreeElement(const std::string & v)
    : m_value(v) {}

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

    void clearChilds() {
        m_childs.clear();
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

    inline void insertEndChild(SPtr child) { m_childs.push_back(child); }

    static inline TreeElement::SPtr create(const std::string & name) { return TreeElement::SPtr(new TreeElement(name)); }

private:
    std::string m_value;
    std::map<std::string,std::string> m_attributes;
    ChildElements m_childs;
};

class XmlLoader {
public:

    static bool load_document(TreeElement::SPtr & root, const std::string filename);

    static bool save_document(TreeElement::SPtr root, const std::string filename);

};

}
