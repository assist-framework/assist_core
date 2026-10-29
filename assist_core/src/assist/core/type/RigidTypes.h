#pragma once

#include <assist/core/type/Vec.h>
#include <assist/core/type/Mat.h>
#include <assist/core/type/Quat.h>
#include <string>
#include <vector>
#include <limits>

namespace assist {

namespace core {

template<int N,class real>
class Rigid {
public:
    typedef Vec<N,real> Pos;
    typedef Quater<real> Rot;

    typedef Rigid<N,real> Coord;

public:

    typedef real Real;

    enum { total_size = (unsigned) Pos::total_size + (unsigned) Rot::total_size };

    Rigid() {}

    constexpr Rigid(const Pos & p, const Rot & q) : m_position(p), m_orientation(q) {}

    Rigid(const Mat4x4 & m) {
        m_position = Vec3d(m[0][3],m[1][3],m[2][3]);

        Mat3x3d mrot(Mat3x3d::Line(m[0][0],m[0][1],m[0][2]),
                     Mat3x3d::Line(m[1][0],m[1][1],m[1][2]),
                     Mat3x3d::Line(m[2][0],m[2][1],m[2][2]));

        m_orientation.fromMatrix(mrot);
    }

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
    template<class M>
    void fromMatrix(const M& m)
    {
        m_position[0] = m[0][3];
        m_position[1] = m[1][3];
        m_position[2] = m[2][3];
        Mat<3,3,Real> rot;
        rot = m;
        m_orientation.fromMatrix(rot);
    }

    void operator*=(const Rigid & R) {
        Mat4x4d T1 = this->transform();
        Mat4x4d T2 = R.transform();

        Mat4x4d T3=T1*T2;

        Mat3x3d M;
        for (unsigned j=0;j<3;j++) {
            m_position[j]=T3[j][3];
            for (unsigned i=0;i<3;i++)
                M[j][i] = T3[j][i];
        }

        m_orientation.fromMatrix(M);
        m_orientation.normalize();
    }

    Rigid operator*(const Rigid & R) const {
        Mat4x4d T1 = this->transform();
        Mat4x4d T2 = R.transform();

        Mat4x4d T3=T1*T2;

        Mat3x3d M;
        Vec3d p;
        for (unsigned j=0;j<3;j++) {
            p[j]=T3[j][3];
            for (unsigned i=0;i<3;i++)
                M[j][i] = T3[j][i];
        }

        Quat q;
        q.fromMatrix(M);
        q.normalize();

        return Rigid(p,q);
    }

    Mat4x4d transform() const {
        Mat4x4d res;

        Mat3x3d M ;
        m_orientation.toMatrix(M);

        for (unsigned j=0;j<3;j++)
            for (unsigned i=0;i<3;i++)
                res[j][i] = M[j][i];

        for (unsigned j=0;j<3;j++) {
            res[j][3]=m_position[j];
            res[3][j]=0.0;
        }

        res[3][3]=1;

        return res;
    }


    void writeOpenGlMatrix(double * res) const {
      Mat3x3d M;
      m_orientation.toMatrix(M);

      for (unsigned j=0;j<3;j++) {
          for (unsigned i=0;i<3;i++)
              res[i*4+j] = M(j,i);
      }

      res[3*4+0]=m_position[0];
      res[3*4+1]=m_position[1];
      res[3*4+2]=m_position[2];

      res[0*4+3]=0;
      res[1*4+3]=0;
      res[2*4+3]=0;
      res[3*4+3]=1;
    }

private:
    Pos m_position;
    Rot m_orientation;

};

}

//template<int N,class Real>
//using core::RigidCoord=Rigid<N,Real>;

typedef core::Rigid<3,double> Rigid3dTypes;
typedef core::Rigid<3,float> Rigid3fTypes;
typedef core::Rigid<3,double> Rigid;
typedef core::Rigid<3,double> Rigid3d;

}
