#pragma once

#include <ros2/flow/data/Data.h>
#include <ros2/flow/helper/FileRepository.h>

namespace ros2::flow {

template<class CONTAINER>
class ListOption {
public:

    friend std::istream& operator >> ( std::istream& in, ListOption & d) {
        std::string read;
        in >> read;
        d.setSelected(read);
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const ListOption & d) {
        out << d.toString();
        return out;
    }

    static CONTAINER s_empty;

    ListOption()
    : m_vector(NULL)
    , m_selected(0) {}

    ListOption(const std::vector<CONTAINER> * o)
    : m_vector(o)
    , m_selected(0) {}

    ListOption(const ListOption & l)
    : m_vector(l.m_vector)
    , m_selected(l.m_selected) {}

    ListOption<CONTAINER> & operator=(const ListOption<CONTAINER> & o) {
        this->m_vector = o.m_vector;
        this->m_selected = o.m_selected;
        return *this;
    }

    CONTAINER selected() const {
        if (m_vector==NULL) return CONTAINER();
        if (m_selected>=m_vector->size()) return CONTAINER();
        return (*m_vector)[m_selected];
    }

    void setSelected(typename CONTAINER::const_iterator it) {
        m_selected = it;
    }

    void setSelected(std::string read) {
        if (m_vector==NULL) return ;

        unsigned i=0;
        for (auto it=m_vector->cbegin();it!=m_vector->cend();it++) {
            std::ostringstream ss;
            ss << *(it);
            std::string it_str = ss.str();

            if (it_str == read) {
                m_selected = i;
                return;
            }
            i++;
        }

        std::cerr << "Cannot set value to " << read << " since it's not in the options " << std::endl;
    }

    std::string toString() const {
        if (m_selected >= m_vector->size()) return "";
        if (m_vector==NULL) return "";

        std::ostringstream ss;
        ss << (*m_vector)[m_selected];
        return ss.str();
    }

    const std::vector<CONTAINER> * getVector() const {
        return m_vector;
    }

    unsigned getSelectedIndex() const {
        return m_selected;
    }

    void setSelectedIndex(unsigned s) {
        m_selected = s;
    }

protected:
    const std::vector<CONTAINER> * m_vector;
    unsigned m_selected;
};

}
