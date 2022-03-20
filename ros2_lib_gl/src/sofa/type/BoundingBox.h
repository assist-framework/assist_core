#pragma once

#include <sofa/type/Vec.h>

namespace sofa {

namespace type {
	
class BoundingBox {
public:

    BoundingBox() {
        m_data[0] = std::numeric_limits<double>::max();
        m_data[1] = std::numeric_limits<double>::max();
        m_data[2] = std::numeric_limits<double>::max();

        m_data[3] = -std::numeric_limits<double>::max();
        m_data[4] = -std::numeric_limits<double>::max();
        m_data[5] = -std::numeric_limits<double>::max();
    }

    BoundingBox(type::Vector3 min, type::Vector3 max) {
        m_data[0] = min[0];
        m_data[1] = min[1];
        m_data[2] = min[2];

        m_data[3] = max[0];
        m_data[4] = max[0];
        m_data[5] = max[0];
    }

    bool contains(double x, double y, double z) const {
        return (x >= m_data[0] && x <= m_data[3] &&
                y >= m_data[1] && y <= m_data[4] &&
                z >= m_data[2] && z <= m_data[5]);
    }

    bool contains(const double * ptr) const {
        return contains(ptr[0],ptr[1],ptr[2]);
    }

    void addPoint(double x, double y, double z) {
        if (x < m_data[0]) m_data[0] = x;
        if (x > m_data[3]) m_data[3] = x;

        if (y < m_data[1]) m_data[1] = y;
        if (y > m_data[4]) m_data[4] = y;

        if (z < m_data[2]) m_data[2] = z;
        if (z > m_data[5]) m_data[5] = z;
    }

    double norm() const {
        if (m_data[0]>m_data[3]) return 0.0;
        if (m_data[1]>m_data[4]) return 0.0;
        if (m_data[2]>m_data[5]) return 0.0;

        return (type::Vector3(maxBBoxPtr()) - type::Vector3(minBBoxPtr())).norm();
    }

    void addPoint(const double * ptr) {
        addPoint(ptr[0],ptr[1],ptr[2]);
    }

    void include(const type::Vec<3,double> & p) {
        addPoint(p[0],p[1],p[2]);
    }

    const double * minBBoxPtr() const {
        return m_data;
    }

    const double * maxBBoxPtr() const {
        return m_data+3;
    }

    double * minBBoxPtr() {
        return m_data;
    }

    double * maxBBoxPtr() {
        return m_data+3;
    }

    const type::Vector3 minBBox() const {
        return type::Vector3(m_data);
    }

    const type::Vector3 maxBBox() const {
        return type::Vector3(m_data+3);
    }

    /// Read from an input stream
    friend std::istream& operator >> ( std::istream& in, BoundingBox & v )
    {
            for( int i=0; i<6; ++i ) in>>v.m_data[i];

            //normalize the box
            for (int i=0;i<3;i++) {
                if (v.m_data[i] > v.m_data[i+3]) {
                    double tmp = v.m_data[i+3];
                    v.m_data[i+3] = v.m_data[i];
                    v.m_data[i] = tmp;
                }
            }

            return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const BoundingBox & v )
    {
            for( int i=0; i<5; ++i ) out<<v.m_data[i]<<" ";
            out<<v.m_data[5];
            return out;
    }

    bool isValid() {
        return ((m_data[0] < m_data[3]) &&
                (m_data[1] < m_data[4]) &&
                (m_data[2] < m_data[5]));
    }

private:
    double m_data[6];
};

}

}
