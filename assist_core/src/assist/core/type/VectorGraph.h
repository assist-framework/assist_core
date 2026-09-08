#pragma once

#include <vector>
#include <unordered_map>
#include <string>
#include <cstddef>

namespace assist::core {

class VectorGraph {
private:

    struct GraphData {
        std::vector<double> data;
        std::size_t index = 0;

        void ensureSize(std::size_t maxSize) {
            if (maxSize > 0 && data.capacity() < maxSize)
                data.reserve(maxSize);
        }
    };

public:
    enum class Mode {
        CLEAR_PERIODIC,  // reset quand plein
        CIRCULAR,        // réécriture circulaire
        MANUAL           // accumulation jusqu'au clear
    };

    static const char* getDescription() { return "Named numeric series for plotting measurements and values over time."; }

    VectorGraph(const VectorGraph& other)
    : m_graphs(other.m_graphs), m_maxSize(other.m_maxSize), m_mode(other.m_mode) {}

    VectorGraph(Mode mode = Mode::MANUAL, std::size_t maxSize = 500)
        : m_maxSize(maxSize), m_mode(mode) {}

    /* ===================== INSERT ===================== */

    void insert(const std::string& name, double value) {
        auto& g = m_graphs[name];
        g.ensureSize(m_maxSize);

        switch (m_mode) {
        case Mode::CLEAR_PERIODIC:
            if (g.data.size() >= m_maxSize && m_maxSize > 0)
                g.data.clear();
            g.data.push_back(value);
            break;

        case Mode::CIRCULAR:
            if (m_maxSize == 0) return;
            if (g.data.size() < m_maxSize)
                g.data.resize(m_maxSize);

            g.data[g.index] = value;
            g.index = (g.index + 1) % m_maxSize;
            break;

        case Mode::MANUAL:
            g.data.push_back(value);
            break;
        }
    }

    /* ===================== CLEAR ===================== */

    void clear(const std::string& name) {
        auto it = m_graphs.find(name);
        if (it != m_graphs.end()) {
            it->second.data.clear();
            it->second.index = 0;
        }
    }

    void clearAll() {
        for (auto& [_, g] : m_graphs) {
            g.data.clear();
            g.index = 0;
        }
    }


    /* ===================== ACCESS ===================== */

    const std::unordered_map<std::string, GraphData>& graphs() const {
        return m_graphs;
    }

    const std::vector<double>& values(const std::string& name) const {
        static const std::vector<double> empty;
        auto it = m_graphs.find(name);
        return (it != m_graphs.end()) ? it->second.data : empty;
    }

    std::size_t count(const std::string& name) const {
        auto it = m_graphs.find(name);
        return (it != m_graphs.end()) ? it->second.data.size() : 0;
    }

    /* ===================== CONFIG ===================== */

    void setMaxSize(std::size_t s) { m_maxSize = s; }
    std::size_t maxSize() const { return m_maxSize; }

    void setMode(Mode m) { m_mode = m; }
    Mode mode() const { return m_mode; }

    friend std::ostream& operator<<(std::ostream& out, const VectorGraph& vg) {
        out << "VectorGraph {\n";
        out << "  maxSize=" << vg.m_maxSize << "\n";
        out << "  mode=";

        switch (vg.m_mode) {
        case Mode::CLEAR_PERIODIC: out << "CLEAR_PERIODIC"; break;
        case Mode::CIRCULAR:       out << "CIRCULAR"; break;
        case Mode::MANUAL:         out << "MANUAL"; break;
        }

        out << "\n";
        out << "  graphs=" << vg.m_graphs.size() << "\n";

        for (const auto& [name, g] : vg.m_graphs) {
            out << "  [" << name << "] size=" << g.data.size() << " values=";
            for (double v : g.data)
                out << v << " ";
            out << "\n";
        }

        out << "}";
        return out;
    }

    friend std::istream& operator>>(std::istream& in, VectorGraph& vg) {
        std::string name;
        std::size_t count;

        if (!(in >> name >> count))
            return in;

        vg.clear(name);

        for (std::size_t i = 0; i < count; ++i) {
            double v;
            in >> v;
            vg.insert(name, v);
        }

        return in;
    }

    VectorGraph & operator=(const VectorGraph & o) {
        m_graphs = o.m_graphs;
        m_maxSize = o.m_maxSize;
        m_mode = o.m_mode;
        return *this;
    }

private:


    std::unordered_map<std::string, GraphData> m_graphs;
    std::size_t m_maxSize;
    Mode m_mode;
};

} // namespace assist::core
