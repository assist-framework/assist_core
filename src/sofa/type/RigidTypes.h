#pragma once

#include <sofa/type/Vec.h>
#include <sofa/type/Mat.h>
#include <sofa/type/Quat.h>
#include <string>
#include <vector>
#include <limits>

namespace sofa {

namespace type {

template<int N,class Real>
class Rigid {
public:
    typedef Vec<N,Real> Pos;
    typedef Quater<Real> Rot;

    typedef Rigid<N,Real> Coord;

public:

    Rigid() {}

    Rigid(const Pos & p, const Rot & q) : m_position(p), m_orientation(q) {}

    double & operator[](int i) {
        return m_position[i]; // if i>3 it will return orientation
    }

    const double & operator[](int i) const {
        return m_position[i]; // if i>3 it will return orientation
    }

    static size_t size() {
        return Pos::size() + Rot::size();
    }

    double * data() {
        return m_position.data();
    }

    /// Read from an input stream
    friend std::istream& operator >> ( std::istream& in, Rigid<N,Real> & v )
    {
        in >> v.m_position >> v.m_orientation;
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator << ( std::ostream& out, const Rigid<N,Real> & v )
    {
        out << v.m_position << " " << v.m_orientation ;
        return out;
    }

    Pos & getCenter() {
        return m_position;
    }

    Rot & getOrientation() {
        return m_orientation;
    }

    const Pos & getCenter() const {
        return m_position;
    }

    const Rot & getOrientation() const {
        return m_orientation;
    }

    /// Set from the given matrix
    template<class Mat>
    void fromMatrix(const Mat& m)
    {
        m_position[0] = m[0][3];
        m_position[1] = m[1][3];
        m_position[2] = m[2][3];
        sofa::type::Mat<3,3,Real> rot; rot = m;
        m_orientation.fromMatrix(rot);
    }

private:
    Pos m_position;
    Rot m_orientation;

};

template<int N,class Real>
using RigidCoord=Rigid<N,Real>;

typedef Rigid<3,double> Rigid3dTypes;

}

}
