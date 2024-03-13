#pragma once

#include <vector>
#include <iostream>
#include <set>

namespace assist::core {

template<class T>
class VectorGraph {
public:
    typedef enum {
        GRAPH_CONTINUE,
        GRAPH_CLEAR,
    } GRAPH_TYPE;

    VectorGraph(unsigned m = 0,GRAPH_TYPE t = GRAPH_CONTINUE)
    : m_max_size(m)
    , m_type(t)
    , m_id(0) {}

    friend inline std::istream& operator >> ( std::istream& in, VectorGraph & ) {
        return in;
    }

    friend inline std::ostream& operator << ( std::ostream& out, const VectorGraph & ) {
        return out;
    }

    void insert(const T & d) {
        if (m_max_size==0) return;
        if (m_type == GRAPH_CLEAR) {
            if (m_data.size()>=m_max_size) m_data.clear();
            m_data.push_back(d);
        } else if (m_type == GRAPH_CONTINUE) {
            if (m_data.size()!=m_max_size) {
                m_data.resize(m_max_size);
                m_id = 0;
            }

            if (m_id >= m_data.size()) m_id = 0;
            m_data[m_id] = d;
            m_id++;
        }
    }

    const T * values() const { return m_data.data(); }

    unsigned count() const { return m_data.size(); }

    unsigned getMaxValues() const { return m_max_size; }

    void setMaxVal(unsigned i) {
        m_max_size = i;
    }

    GRAPH_TYPE getType() const {
        return m_type;
    }

    void setType(GRAPH_TYPE t) {
        m_type = t;
    }

private:
    unsigned m_max_size;
    std::vector<T> m_data;
    GRAPH_TYPE m_type;
    unsigned m_id;
};

}
