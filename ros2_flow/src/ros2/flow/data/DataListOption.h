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
    : m_options(s_empty){
        m_selected = s_empty.cbegin();
    }

    ListOption(const CONTAINER * o)
    : m_options(o) {
        m_selected = cbegin();
    }

    ListOption(const ListOption & l)
    : m_options(l.m_options)
    , m_selected(l.m_selected) {}

    ListOption<CONTAINER> & operator=(const ListOption<CONTAINER> & o) {
        this->m_options = o.m_options;
        this->m_selected = o.m_selected;
        return *this;
    }

    typename CONTAINER::const_iterator cbegin() const {
        return m_options->cbegin();
    }

    typename CONTAINER::const_iterator cend() const {
        return m_options->cend();
    }

    typename CONTAINER::const_iterator selected() const {
        return m_selected;
    }

    void setSelected(typename CONTAINER::const_iterator it) {
        m_selected = it;
    }

    void setSelected(std::string read) {
        for (auto it=cbegin();it!=cend();it++) {
            std::ostringstream ss;
            ss << *(it);
            std::string it_str = ss.str();

            if (it_str == read) {
                m_selected = it;
                return;
            }
        }

        std::cerr << "Cannot set value to " << read << " since it's not in the options " << std::endl;
    }

    std::string toString() const {
        if (m_selected == cend()) return "";

        std::ostringstream ss;
        ss << *(selected());
        return ss.str();
    }


protected:
    const CONTAINER * m_options;
    typename CONTAINER::const_iterator m_selected;
};

}
