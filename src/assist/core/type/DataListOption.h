#pragma once

#include <assist/core/helper/FileRepository.h>
#include <assist/core/type/Pair.h>

#include <vector>
#include <variant>
#include <sstream>
#include <iostream>
#include <iterator>

namespace assist::core {

template<class CONTAINER>
class ListOption
{
public:

    using Vector = std::vector<CONTAINER>;

    // ---------------------------------------
    // Constructors
    // ---------------------------------------

    ListOption()
    : m_external_storage(NULL)
    , m_selected(0)
    {}

    ListOption(const Vector* external)
    : m_external_storage(external)
    , m_selected(0)
    {}

    // ---------------------------------------
    // Selection
    // ---------------------------------------

    const CONTAINER * getSelected() const {
        const Vector* v = vector();

        if (!v || m_selected >= v->size())
            return nullptr;

        return &(*v)[m_selected];
    }

    unsigned getSelectedIndex() const
    {
        return m_selected;
    }

    void setSelectedIndex(unsigned s)
    {
        m_selected = s;
    }

    void setSelected(typename Vector::const_iterator it)
    {
        const Vector* v = vector();
        if (!v) return;

        m_selected = static_cast<unsigned>(std::distance(v->cbegin(), it));
    }

    void addUnique(const std::string & str) {
        Vector* v = mutableVector();
        if (!v) return;

        for (unsigned i=0;i<v->size();i++) {
            if (str == (*v)[i]) return;
        }
        v->push_back(str);
    }

    void setSelected(const std::string& read)
    {
        if (read.empty()) return;

        Vector* v = mutableVector();
        if (!v) return;

        unsigned i = 0;

        for (auto it = v->cbegin(); it != v->cend(); ++it) {
            if ((*v)[i] == read) {
                m_selected = i;
                return;
            }

            ++i;
        }

        v->push_back(read);
        m_selected = 0;
        // std::cerr << "ListOption: value not found: "
        //           << read << std::endl;
    }

    // ---------------------------------------
    // String conversion
    // ---------------------------------------

    std::string toString() const {
        const Vector* v = vector();

        if (!v || m_selected >= v->size())
            return "";

        std::ostringstream ss;
        ss << (*v)[m_selected];
        return ss.str();
    }

    // ---------------------------------------
    // Accessors
    // ---------------------------------------

    const Vector & getVector() const {
        return *(vector());
    }

    Vector & getVector() {
        return *(mutableVector());
    }

    // ---------------------------------------
    // IO
    // ---------------------------------------

    friend std::istream& operator>>(std::istream& in, ListOption& d)
    {
        std::string read;
        std::getline(in, read);
        d.setSelected(read);
        return in;
    }

    friend std::ostream& operator<<(std::ostream& out, const ListOption& d)
    {
        out << d.toString();
        return out;
    }

private:
    std::vector<CONTAINER> * m_external_storage;
    std::vector<CONTAINER> m_internal_storage;
    unsigned m_selected;

    const Vector* vector() const {
        if (m_external_storage) return m_external_storage;
        return &m_internal_storage;
    }

    Vector* mutableVector() {
        if (m_external_storage) return m_external_storage;
        return &m_internal_storage;
    }
};

} // namespace assist::core
