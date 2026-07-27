#pragma once

#include <assist/core/type/Mat.h>
#include <assist/core/type/Vec.h>
#include <assist/core/type/fixed_array.h>
#include <cmath>
#include <cassert>
#include <iostream>

namespace assist {

namespace core {

#define RENORMCOUNT 50

template<class real>
class Quater : public fixed_array<real,4> {

public:

    typedef real Real;
    typedef int size_type;


    // Constructor

    Quater()
    {
        clear();
    }


    Quater(Real x, Real y, Real z, Real w)
    {
        set(x,y,z,w);
    }


    Quater( const Vec<3,Real>& axis, Real angle )
    {
        axisToQuat(axis,angle);
    }

    // Destructor

    ~Quater()
    {
    }

    template<class Real2>
    Quater(const Real2 q[]) { for (int i=0; i<4; i++) this->elems[i] = (Real)q[i]; }
    template<class Real2>
    Quater(const Quater<Real2>& q) { for (int i=0; i<4; i++) this->elems[i] = (Real)q[i]; }

    static Quater identity()
    {
        return Quater(0,0,0,1);
    }


    void set(Real x, Real y, Real z, Real w)
    {
        this->elems[0] = x;
        this->elems[1] = y;
        this->elems[2] = z;
        this->elems[3] = w;
    }


    /// Cast into a standard C array of elements.
    const Real* ptr() const
    {
        return this->elems;
    }

    /// Cast into a standard C array of elements.
    Real* ptr()
    {
        return this->elems;
    }

    /// Cast into a standard C array of elements.
    Real* data()
    {
        return this->elems;
    }

    void clear()
    {
        this->elems[0]=0.0;
        this->elems[1]=0.0;
        this->elems[2]=0.0;
        this->elems[3]=1.0;
    }

    template<class Mat33>
    void toMatrix(Mat33 &m) const
    {
        m[0][0] = (typename Mat33::Real) (1 - 2 * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]));
        m[0][1] = (typename Mat33::Real) (2 * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3]));
        m[0][2] = (typename Mat33::Real) (2 * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3]));

        m[1][0] = (typename Mat33::Real) (2 * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3]));
        m[1][1] = (typename Mat33::Real) (1 - 2 * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]));
        m[1][2] = (typename Mat33::Real) (2 * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]));

        m[2][0] = (typename Mat33::Real) (2 * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3]));
        m[2][1] = (typename Mat33::Real) (2 * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]));
        m[2][2] = (typename Mat33::Real) (1 - 2 * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]));
    }

    /// Apply the rotation to a given vector
    template<class Vec>
    Vec rotate( const Vec& v ) const
    {
        return Vec(
                    (typename Vec::value_type)((1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]))*v[0] + (2.0f * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3])) * v[1] + (2.0f * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3])) * v[2]),
                (typename Vec::value_type)((2.0f * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3]))*v[0] + (1.0f - 2.0f * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]))*v[1] + (2.0f * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]))*v[2]),
                (typename Vec::value_type)((2.0f * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3]))*v[0] + (2.0f * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]))*v[1] + (1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]))*v[2])
                );

    }

    /// Apply the inverse rotation to a given vector
    template<class Vec>
    Vec inverseRotate( const Vec& v ) const
    {
        return Vec(
                    (typename Vec::value_type)((1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]))*v[0] + (2.0f * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3])) * v[1] + (2.0f * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3])) * v[2]),
                (typename Vec::value_type)((2.0f * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3]))*v[0] + (1.0f - 2.0f * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]))*v[1] + (2.0f * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]))*v[2]),
                (typename Vec::value_type)((2.0f * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3]))*v[0] + (2.0f * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]))*v[1] + (1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]))*v[2])
                );

    }

    /// Given two Quaters, multiply them together to get a third quaternion.
    //template <class T>
    //friend Quater<T> operator*(const Quater<T>& q1, const Quater<T>& q2);

    Real& operator[](int index)
    {
        assert(index >= 0 && index < 4);
        return this->elems[index];
    }

    const Real& operator[](int index) const
    {
        assert(index >= 0 && index < 4);
        return this->elems[index];
    }



    /// Create using rotation vector (axis*angle) given in parent coordinates
    template<class V>
    static Quater createFromRotationVector(const V& a)
    {
        Real phi = (Real)sqrt(a*a);
        if( phi < 1.0e-5 )
            return Quater(0,0,0,1);
        else
        {
            Real nor = 1/phi;
            Real s = (Real)sin(phi/2);
            return Quater( a[0]*s*nor, a[1]*s*nor,a[2]*s*nor, (Real)cos(phi/2) );
        }
    }

    /// Create a quaternion from Euler angles
    static Quater createQuaterFromEuler( Vec<3,Real> v)
    {
        Real quat[4];      Real a0 = v.elems[0];
        Real a1 = v.elems[1];
        Real a2 = v.elems[2];
        quat[3] = cos(a0/2)*cos(a1/2)*cos(a2/2) + sin(a0/2)*sin(a1/2)*sin(a2/2);
        quat[0] = sin(a0/2)*cos(a1/2)*cos(a2/2) - cos(a0/2)*sin(a1/2)*sin(a2/2);
        quat[1] = cos(a0/2)*sin(a1/2)*cos(a2/2) + sin(a0/2)*cos(a1/2)*sin(a2/2);
        quat[2] = cos(a0/2)*cos(a1/2)*sin(a2/2) - sin(a0/2)*sin(a1/2)*cos(a2/2);
        Quater quatResult( quat[0], quat[1], quat[2], quat[3] );
        return quatResult;
    }


    /// Create a quaternion from Euler angles
    static Quater fromEuler( Real alpha, Real beta, Real gamma ){
        return createQuaterFromEuler( Vec<3,Real>(alpha, beta, gamma) );
    }

    /// Create using the entries of a rotation vector (axis*angle) given in parent coordinates
    template<class T>
    static Quater createFromRotationVector(T a0, T a1, T a2 )
    {
        Real phi = (Real)sqrt((Real)(a0*a0+a1*a1+a2*a2));
        if( phi < 1.0e-5 )
            return Quater(0,0,0,1);
        else
        {
            Real nor = 1/phi;
            Real s = (Real)sin(phi/2.0);
            return Quater( a0*s*nor, a1*s*nor,a2*s*nor, (Real)cos(phi/2.0) );
        }
    }
    /// Create using rotation vector (axis*angle) given in parent coordinates
    template<class V>
    static Quater set(const V& a) { return createFromRotationVector(a); }

    /// Create using using the entries of a rotation vector (axis*angle) given in parent coordinates
    template<class T>
    static Quater set(T a0, T a1, T a2) { return createFromRotationVector(a0,a1,a2); }

    /// Return the quaternion resulting of the movement between 2 quaternions
    Quater quatDiff( Quater a, const Quater& b)
    {
        // If the axes are not oriented in the same direction, flip the axis and angle of a to get the same convention than b
        if (a[0]*b[0]+a[1]*b[1]+a[2]*b[2]+a[3]*b[3]<0)
        {
            a[0] = -a[0];
            a[1] = -a[1];
            a[2] = -a[2];
            a[3] = -a[3];
        }

        Quater q = b.inverse() * a;
        return q;
    }

    /// Return the eulerian vector resulting of the movement between 2 quaternions
    Vec<3,Real> angularDisplacement( Quater a, const Quater& b)
    {
        return quatDiff(a,b).quatToRotationVector();    // Use of quatToRotationVector instead of toEulerVector:
        // this is done to keep the old behavior (before the
        // correction of the toEulerVector function).
    }

    bool operator==(const Quater& q) const
    {
        for (int i=0; i<4; i++)
            if ( std::abs( this->elems[i] - q.elems[i] ) > EQUALITY_THRESHOLD ) return false;
        return true;
    }

    bool operator!=(const Quater& q) const
    {
        for (int i=0; i<4; i++)
            if ( std::abs( this->elems[i] - q.elems[i] ) > EQUALITY_THRESHOLD ) return true;
        return false;
    }

    /// write to an output stream
    inline friend std::ostream& operator << ( std::ostream& out, const Quater& v )
    {
        out<<v.elems[0]<<" "<<v.elems[1]<<" "<<v.elems[2]<<" "<<v.elems[3];
        return out;
    }
    /// read from an input stream
    inline friend std::istream& operator >> ( std::istream& in, Quater& v )
    {
        in>>v.elems[0]>>v.elems[1]>>v.elems[2]>>v.elems[3];
        v.normalize();
        return in;
    }

    enum { static_size = 4 };
    static size_type size() {return 4;}

    /// Compile-time constant specifying the number of scalars within this vector (equivalent to the size() method)
    enum { total_size = 4 };
    /// Compile-time constant specifying the number of dimensions of space (NOT equivalent to total_size for quaternions)
    enum { spatial_dimensions = 3 };

    /// Given two rotations, e1 and e2, expressed as quaternion rotations,
    /// figure out the equivalent single rotation and stuff it into dest.
    /// This routine also normalizes the result every RENORMCOUNT times it is
    /// called, to keep error from creeping in.
    ///   NOTE: This routine is written so that q1 or q2 may be the same
    ///  	   as dest (or each other).

    //Quater<Real> operator+(Quater<Real> q1, Quater<Real> q2) const
    Quater<Real> operator+(const Quater<Real> &q1) const
    {
        //    static int	count	= 0;

        Real		t1[4], t2[4], t3[4];
        Real		tf[4];
        Quater<Real>	ret;

        t1[0] = this->elems[0] * q1.elems[3];
        t1[1] = this->elems[1] * q1.elems[3];
        t1[2] = this->elems[2] * q1.elems[3];

        t2[0] = q1.elems[0] * this->elems[3];
        t2[1] = q1.elems[1] * this->elems[3];
        t2[2] = q1.elems[2] * this->elems[3];

        // cross product t3 = q2 x q1
        t3[0] = (q1.elems[1] * this->elems[2]) - (q1.elems[2] * this->elems[1]);
        t3[1] = (q1.elems[2] * this->elems[0]) - (q1.elems[0] * this->elems[2]);
        t3[2] = (q1.elems[0] * this->elems[1]) - (q1.elems[1] * this->elems[0]);
        // end cross product

        tf[0] = t1[0] + t2[0] + t3[0];
        tf[1] = t1[1] + t2[1] + t3[1];
        tf[2] = t1[2] + t2[2] + t3[2];
        tf[3] = this->elems[3] * q1.elems[3] -
                (this->elems[0] * q1.elems[0] + this->elems[1] * q1.elems[1] + this->elems[2] * q1.elems[2]);

        ret.elems[0] = tf[0];
        ret.elems[1] = tf[1];
        ret.elems[2] = tf[2];
        ret.elems[3] = tf[3];

        /*    if (++count > RENORMCOUNT)
    {
        count = 0;
        ret.normalize();
    } */

        ret.normalize();

        return ret;
    }


    //Quater<Real> operator*(const Quater<Real>& q1, const Quater<Real>& q2) const
    Quater<Real> operator*(const Quater<Real>& q1) const
    {
        Quater<Real>	ret;

        ret.elems[3] = this->elems[3] * q1.elems[3] -
                (this->elems[0] * q1.elems[0] +
                this->elems[1] * q1.elems[1] +
                this->elems[2] * q1.elems[2]);
        ret.elems[0] = this->elems[3] * q1.elems[0] +
                this->elems[0] * q1.elems[3] +
                this->elems[1] * q1.elems[2] -
                this->elems[2] * q1.elems[1];
        ret.elems[1] = this->elems[3] * q1.elems[1] +
                this->elems[1] * q1.elems[3] +
                this->elems[2] * q1.elems[0] -
                this->elems[0] * q1.elems[2];
        ret.elems[2] = this->elems[3] * q1.elems[2] +
                this->elems[2] * q1.elems[3] +
                this->elems[0] * q1.elems[1] -
                this->elems[1] * q1.elems[0];

        return ret;
    }


    Quater<Real> operator*(const Real& r) const
    {
        Quater<Real>  ret;
        ret[0] = this->elems[0] * r;
        ret[1] = this->elems[1] * r;
        ret[2] = this->elems[2] * r;
        ret[3] = this->elems[3] * r;
        return ret;
    }



    Quater<Real> operator/(const Real& r) const
    {
        Quater<Real>  ret;
        ret[0] = this->elems[0] / r;
        ret[1] = this->elems[1] / r;
        ret[2] = this->elems[2] / r;
        ret[3] = this->elems[3] / r;
        return ret;
    }


    void operator*=(const Real& r)
    {
        Quater<Real>  ret;
        this->elems[0] *= r;
        this->elems[1] *= r;
        this->elems[2] *= r;
        this->elems[3] *= r;
    }



    void operator/=(const Real& r)
    {
        Quater<Real>  ret;
        this->elems[0] /= r;
        this->elems[1] /= r;
        this->elems[2] /= r;
        this->elems[3] /= r;
    }



    Quater<Real> quatVectMult(const Vec<3,Real>& vect)
    {
        Quater<Real>	ret;

        ret.elems[3] = (Real) (-(this->elems[0] * vect[0] + this->elems[1] * vect[1] + this->elems[2] * vect[2]));
        ret.elems[0] = (Real) (this->elems[3] * vect[0] + this->elems[1] * vect[2] - this->elems[2] * vect[1]);
        ret.elems[1] = (Real) (this->elems[3] * vect[1] + this->elems[2] * vect[0] - this->elems[0] * vect[2]);
        ret.elems[2] = (Real) (this->elems[3] * vect[2] + this->elems[0] * vect[1] - this->elems[1] * vect[0]);

        return ret;
    }


    Quater<Real> vectQuatMult(const Vec<3,Real>& vect)
    {
        Quater<Real>	ret;

        ret[3] = (Real) (-(vect[0] * this->elems[0] + vect[1] * this->elems[1] + vect[2] * this->elems[2]));
        ret[0] = (Real) (vect[0] * this->elems[3] + vect[1] * this->elems[2] - vect[2] * this->elems[1]);
        ret[1] = (Real) (vect[1] * this->elems[3] + vect[2] * this->elems[0] - vect[0] * this->elems[2]);
        ret[2] = (Real) (vect[2] * this->elems[3] + vect[0] * this->elems[1] - vect[1] * this->elems[0]);

        return ret;
    }


    Quater<Real> inverse() const
    {
        Quater<Real>	ret;

        Real		norm	= sqrt(this->elems[0] * this->elems[0] +
                this->elems[1] * this->elems[1] +
                this->elems[2] * this->elems[2] +
                this->elems[3] * this->elems[3]);

        if (norm != 0.0f)
        {
            norm = 1.0f / norm;
            ret.elems[3] = this->elems[3] * norm;
            for (int i = 0; i < 3; i++)
            {
                ret.elems[i] = -this->elems[i] * norm;
            }
        }
        else
        {
            for (int i = 0; i < 4; i++)
            {
                ret.elems[i] = 0.0;
            }
        }

        return ret;
    }

    /// Quater<Real>s always obey:  a^2 + b^2 + c^2 + d^2 = 1.0
    /// If they don't add up to 1.0, dividing by their magnitude will
    /// renormalize them.

    void normalize()
    {
        Real mag = (this->elems[0] * this->elems[0] + this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2] + this->elems[3] * this->elems[3]);
        if( mag != 0)
        {
            Real sqr = static_cast<Real>(1.0 / sqrt(mag));
            for (int i = 0; i < 4; i++)
            {
                this->elems[i] *= sqr;
            }
        }
    }


    void fromFrame(Vec<3,Real>& x, Vec<3,Real>&y, Vec<3,Real>&z)
    {

        Mat<3,3,Real> R(x,y,z);
        R.transpose();
        this->fromMatrix(R);
    }

    void fromMatrix(const Mat<3,3,Real> &m)
    {
        Real tr, s;

        tr = (Real)(m.x().x() + m.y().y() + m.z().z());

        // check the diagonal
        if (tr > 0)
        {
            s = (float)sqrt (tr + 1);
            this->elems[3] = s * 0.5f; // w OK
            s = 0.5f / s;
            this->elems[0] = (Real)((m.z().y() - m.y().z()) * s); // x OK
            this->elems[1] = (Real)((m.x().z() - m.z().x()) * s); // y OK
            this->elems[2] = (Real)((m.y().x() - m.x().y()) * s); // z OK
        }
        else
        {
            if (m.y().y() > m.x().x() && m.z().z() <= m.y().y())
            {
                s = (Real)sqrt ((m.y().y() - (m.z().z() + m.x().x())) + 1.0f);

                this->elems[1] = s * 0.5f; // y OK

                if (s != 0.0f)
                    s = 0.5f / s;

                this->elems[2] = (Real)((m.y().z() + m.z().y()) * s); // z OK
                this->elems[0] = (Real)((m.x().y() + m.y().x()) * s); // x OK
                this->elems[3] = (Real)((m.x().z() - m.z().x()) * s); // w OK
            }
            else if ((m.y().y() <= m.x().x()  &&  m.z().z() > m.x().x())  ||  (m.z().z() > m.y().y()))
            {
                s = (Real)sqrt ((m.z().z() - (m.x().x() + m.y().y())) + 1.0f);

                this->elems[2] = s * 0.5f; // z OK

                if (s != 0.0f)
                    s = 0.5f / s;

                this->elems[0] = (Real)((m.z().x() + m.x().z()) * s); // x OK
                this->elems[1] = (Real)((m.y().z() + m.z().y()) * s); // y OK
                this->elems[3] = (Real)((m.y().x() - m.x().y()) * s); // w OK
            }
            else
            {
                s = (Real)sqrt ((m.x().x() - (m.y().y() + m.z().z())) + 1.0f);

                this->elems[0] = s * 0.5f; // x OK

                if (s != 0.0f)
                    s = 0.5f / s;

                this->elems[1] = (Real)((m.x().y() + m.y().x()) * s); // y OK
                this->elems[2] = (Real)((m.z().x() + m.x().z()) * s); // z OK
                this->elems[3] = (Real)((m.z().y() - m.y().z()) * s); // w OK
            }
        }
    }

    /// Build a rotation matrix, given a quaternion rotation.

    void buildRotationMatrix(Real m[4][4]) const
    {
        m[0][0] = (1 - 2 * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]));
        m[0][1] = (2 * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3]));
        m[0][2] = (2 * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3]));
        m[0][3] = 0;

        m[1][0] = (2 * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3]));
        m[1][1] = (1 - 2 * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]));
        m[1][2] = (2 * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]));
        m[1][3] = 0;

        m[2][0] = (2 * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3]));
        m[2][1] = (2.0f * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]));
        m[2][2] = (1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]));
        m[2][3] = 0;

        m[3][0] = 0;
        m[3][1] = 0;
        m[3][2] = 0;
        m[3][3] = 1;
    }

    /// Write an OpenGL rotation matrix

    void writeOpenGlMatrix(double *m) const
    {
        m[0*4+0] = (1.0 - 2.0 * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]));
        m[1*4+0] = (2.0 * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3]));
        m[2*4+0] = (2.0 * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3]));
        m[3*4+0] = 0.0;

        m[0*4+1] = (2.0 * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3]));
        m[1*4+1] = (1.0 - 2.0 * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]));
        m[2*4+1] = (double) (2.0 * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]));
        m[3*4+1] = 0.0;

        m[0*4+2] = (double) (2.0 * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3]));
        m[1*4+2] = (double) (2.0 * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]));
        m[2*4+2] = (double) (1.0 - 2.0 * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]));
        m[3*4+2] = 0.0;

        m[0*4+3] = 0.0;
        m[1*4+3] = 0.0;
        m[2*4+3] = 0.0;
        m[3*4+3] = 1.0;
    }

    /// Write an OpenGL rotation matrix

    void writeOpenGlMatrix(float *m) const
    {
        m[0*4+0] = (float) (1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[2] * this->elems[2]));
        m[1*4+0] = (float) (2.0f * (this->elems[0] * this->elems[1] - this->elems[2] * this->elems[3]));
        m[2*4+0] = (float) (2.0f * (this->elems[2] * this->elems[0] + this->elems[1] * this->elems[3]));
        m[3*4+0] = 0.0f;

        m[0*4+1] = (float) (2.0f * (this->elems[0] * this->elems[1] + this->elems[2] * this->elems[3]));
        m[1*4+1] = (float) (1.0f - 2.0f * (this->elems[2] * this->elems[2] + this->elems[0] * this->elems[0]));
        m[2*4+1] = (float) (2.0f * (this->elems[1] * this->elems[2] - this->elems[0] * this->elems[3]));
        m[3*4+1] = 0.0f;

        m[0*4+2] = (float) (2.0f * (this->elems[2] * this->elems[0] - this->elems[1] * this->elems[3]));
        m[1*4+2] = (float) (2.0f * (this->elems[1] * this->elems[2] + this->elems[0] * this->elems[3]));
        m[2*4+2] = (float) (1.0f - 2.0f * (this->elems[1] * this->elems[1] + this->elems[0] * this->elems[0]));
        m[3*4+2] = 0.0f;

        m[0*4+3] = 0.0f;
        m[1*4+3] = 0.0f;
        m[2*4+3] = 0.0f;
        m[3*4+3] = 1.0f;
    }

    /// Given an axis and angle, compute quaternion.

    Quater<Real> axisToQuat(Vec<3,Real> a, Real phi)
    {
        if( a.norm() < std::numeric_limits<Real>::epsilon() )
        {
            //		std::cout << "zero norm quaternion" << std::endl;
            this->elems[0] = this->elems[1] = this->elems[2] = (Real)0.0f;
            this->elems[3] = (Real)1.0f;

            return Quater();
        }

        a = a / a.norm();
        this->elems[0] = (Real)a.x();
        this->elems[1] = (Real)a.y();
        this->elems[2] = (Real)a.z();

        this->elems[0] = this->elems[0] * (Real)sin(phi / 2.0);
        this->elems[1] = this->elems[1] * (Real)sin(phi / 2.0);
        this->elems[2] = this->elems[2] * (Real)sin(phi / 2.0);

        this->elems[3] = (Real)cos(phi / 2.0);

        return *this;
    }

    /// Given a quaternion, compute an axis and angle

    void quatToAxis(Vec<3,Real> & axis, Real &angle) const
    {
        Quater<Real> q = *this;
        if(q[3]<0)
            q*=-1; // we only work with theta in [0, PI]

        Real sin_half_theta; // note that sin(theta/2) == norm of the imaginary part for unit quaternion

        // to avoid numerical instabilities of acos for theta < 5�
        if(q[3]>0.999) // theta < 5� -> q[3] = cos(theta/2) > 0.999
        {
            sin_half_theta = sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
            angle = (Real)(2.0 * asin(sin_half_theta));
        }
        else
        {
            Real half_theta = acos(q[3]);
            sin_half_theta = sin(half_theta);
            angle = 2*half_theta;
        }

        assert(sin_half_theta>=0);
        if (sin_half_theta < std::numeric_limits<Real>::epsilon())
            axis = Vec<3,Real>(0.0, 1.0, 0.0);
        else
            axis = Vec<3,Real>(q[0], q[1], q[2])/sin_half_theta;
    }

    /// Given a quaternion, compute rotation vector (axis times angle)

    Vec<3,Real> quatToRotationVector() const
    {

        Quater<Real> q = *this;
        q.normalize();

        Real angle;

        if(q[3]<0)
            q*=-1; // we only work with theta in [0, PI] (i.e. angle in [0, 2*PI])

        Real sin_half_theta; // note that sin(theta/2) == norm of the imaginary part for unit quaternion

        // to avoid numerical instabilities of acos for theta < 5�
        if(q[3]>0.999) // theta < 5� -> q[3] = cos(theta/2) > 0.999
        {
            sin_half_theta = sqrt(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
            angle = (Real)(2.0 * asin(sin_half_theta));
        }
        else
        {
            Real half_theta = acos(q[3]);
            sin_half_theta = sin(half_theta);
            angle = 2*half_theta;
        }

        assert(sin_half_theta>=0);
        Vec<3,Real> rotVector;
        if (sin_half_theta < std::numeric_limits<Real>::epsilon())
            rotVector = Vec<3,Real>(0.0, 0.0, 0.0);
        else
            rotVector = Vec<3,Real>(q[0], q[1], q[2])/sin_half_theta*angle;

        return rotVector;
    }



    Vec<3,Real> toEulerVector() const
    {
        ///    Compute the Euler angles:
        ///    Roll: rotation about the X-axis
        ///    Pitch: rotation about the Y-axis
        ///    Yaw: rotation about the Z-axis

        Quater<Real> q = *this;
        q.normalize();

        // Cancel numerical drifting by clamping on [-1 ; 1]

        Vec<3,Real> vEuler;
        Real y = std::max(Real(-1.0), std::min(Real(1.0), Real(2.)*(q[3]*q[1] - q[2]*q[0])));
        vEuler[0] = atan2(2*(q[3]*q[0] + q[1]*q[2]) , (1-2*(q[0]*q[0] + q[1]*q[1])));   //roll
        vEuler[1] = asin(y);                                    //pitch
        vEuler[2] = atan2(2*(q[3]*q[2] + q[0]*q[1]) , (1-2*(q[1]*q[1] + q[2]*q[2])));   //yaw

//        //https://www.euclideanspace.com/maths/geometry/rotations/conversions/quaternionToEuler/
//        double qx = q[1];
//        double qy = q[2];
//        double qz = q[3];
//        double qw = q[0];

//        vEuler[0] = atan2(2*qx*qw-2*qy*qz , 1 - 2*qx*qx - 2*qz*qz);  //bank
//        vEuler[1] = atan2(2*qy*qw-2*qx*qz , 1 - 2*qy*qy - 2*qz*qz);  //heading
//        vEuler[2] =  asin(2*qx*qy + 2*qz*qw);  //attitude


        return vEuler;
    }

    /*! Returns the slerp interpolation of Quaternions \p a and \p b, at time \p t.

 \p t should range in [0,1]. Result is \p a when \p t=0 and \p b when \p t=1.

 When \p allowFlip is \c true (default) the slerp interpolation will always use the "shortest path"
 between the Quaternions' orientations, by "flipping" the source Quaternion if needed (see
 negate()). */

    void slerp(const Quater& a, const Quater& b, Real t, bool allowFlip)
    {
        Real cosAngle =  (Real)(a[0]*b[0] + a[1]*b[1] + a[2]*b[2] + a[3]*b[3]);

        Real c1, c2;
        // Linear interpolation for close orientations
        if ((1.0 - std::abs(cosAngle)) < 0.01)
        {
            c1 = 1.0f - t;
            c2 = t;
        }
        else
        {
            // Spherical interpolation
            Real angle    = (Real)acos((Real)std::abs((Real)cosAngle));
            Real sinAngle = (Real)sin((Real)angle);
            c1 = (Real)sin(angle * (1.0f - t)) / sinAngle;
            c2 = (Real)sin(angle * t) / sinAngle;
        }

        // Use the shortest path
        if (allowFlip && (cosAngle < 0.0f))
            c1 = -c1;

        this->elems[0] = c1*a[0] + c2*b[0];
        this->elems[1] = c1*a[1] + c2*b[1];
        this->elems[2] = c1*a[2] + c2*b[2];
        this->elems[3] = c1*a[3] + c2*b[3];
    }

    Quater<Real> slerp(Quater<Real> &q1, Real t)
    {
        Quater<Real> q0_1;
        for (unsigned int i = 0 ; i<3 ; i++)
            q0_1[i] = -this->elems[i];

        q0_1[3] = this->elems[3];

        q0_1 = q1 * q0_1;

        Vec<3,Real> axis, temp;
        Real angle;

        q0_1.quatToAxis(axis, angle);

        temp = axis * sin(t * angle);
        for (unsigned int i = 0 ; i<3 ; i++)
            q0_1[i] = temp[i];

        q0_1[3] = cos(t * angle);
        q0_1 = q0_1 * (*this);
        return q0_1;
    }

    // Given an axis and angle, compute quaternion.

    Quater<Real> slerp2(Quater<Real> &q1, Real t)
    {
        // quaternion to return
        Quater<Real> qm;

        // Calculate angle between them.
        double cosHalfTheta = this->elems[3] * q1[3] + this->elems[0] * q1[0] + this->elems[1] * q1[1] + this->elems[2] * q1[2];
        // if qa=qb or qa=-qb then theta = 0 and we can return qa
        if (std::abs(cosHalfTheta) >= 1.0)
        {
            qm[3] = this->elems[3]; qm[0] = this->elems[0]; qm[1] = this->elems[1]; qm[2] = this->elems[2];
            return qm;
        }
        // Calculate temporary values.
        double halfTheta = acos(cosHalfTheta);
        double sinHalfTheta = sqrt(1.0 - cosHalfTheta*cosHalfTheta);
        // if theta = 180 degrees then result is not fully defined
        // we could rotate around any axis normal to qa or qb
        if (std::abs(sinHalfTheta) < 0.001)
        {
            qm[3] = (Real)(this->elems[3] * 0.5 + q1[3] * 0.5);
            qm[0] = (Real)(this->elems[0] * 0.5 + q1[0] * 0.5);
            qm[1] = (Real)(this->elems[1] * 0.5 + q1[1] * 0.5);
            qm[2] = (Real)(this->elems[2] * 0.5 + q1[2] * 0.5);
            return qm;
        }
        double ratioA = sin((1 - t) * halfTheta) / sinHalfTheta;
        double ratioB = sin(t * halfTheta) / sinHalfTheta;
        //calculate Quaternion.
        qm[3] = (Real)(this->elems[3] * ratioA + q1[3] * ratioB);
        qm[0] = (Real)(this->elems[0] * ratioA + q1[0] * ratioB);
        qm[1] = (Real)(this->elems[1] * ratioA + q1[1] * ratioB);
        qm[2] = (Real)(this->elems[2] * ratioA + q1[2] * ratioB);
        return qm;

    }


    static Quater<Real> createQuaterFromFrame(const Vec<3, Real> &lox, const Vec<3, Real> &loy,const Vec<3, Real> &loz)
    {
        Quater<Real> q;
        Mat<3,3, Real> m;

        for (unsigned int i=0 ; i<3 ; i++)
        {
            m[i][0] = lox[i];
            m[i][1] = loy[i];
            m[i][2] = loz[i];
        }
        q.fromMatrix(m);
        return q;
    }

    /// Print quaternion (C style)

    void print()
    {
        printf("(%f, %f ,%f, %f)\n", this->elems[0], this->elems[1], this->elems[2], this->elems[3]);
    }


    void operator+=(const Quater<Real>& q2)
    {
        //    static int	count	= 0;

        Real t1[4], t2[4], t3[4];
        Quater<Real> q1 = (*this);
        t1[0] = q1.elems[0] * q2.elems[3];
        t1[1] = q1.elems[1] * q2.elems[3];
        t1[2] = q1.elems[2] * q2.elems[3];

        t2[0] = q2.elems[0] * q1.elems[3];
        t2[1] = q2.elems[1] * q1.elems[3];
        t2[2] = q2.elems[2] * q1.elems[3];

        // cross product t3 = q2 x q1
        t3[0] = (q2.elems[1] * q1.elems[2]) - (q2.elems[2] * q1.elems[1]);
        t3[1] = (q2.elems[2] * q1.elems[0]) - (q2.elems[0] * q1.elems[2]);
        t3[2] = (q2.elems[0] * q1.elems[1]) - (q2.elems[1] * q1.elems[0]);
        // end cross product

        this->elems[0] = t1[0] + t2[0] + t3[0];
        this->elems[1] = t1[1] + t2[1] + t3[1];
        this->elems[2] = t1[2] + t2[2] + t3[2];
        this->elems[3] = q1.elems[3] * q2.elems[3] -
                (q1.elems[0] * q2.elems[0] + q1.elems[1] * q2.elems[1] + q1.elems[2] * q2.elems[2]);

        /*    if (++count > RENORMCOUNT)
    {
        count = 0;
        normalize();
    } */

        normalize();
    }


    void operator*=(const Quater<Real>& q1)
    {
        Quater<Real> q2 = *this;
        this->elems[3] = q2.elems[3] * q1.elems[3] -
                (q2.elems[0] * q1.elems[0] +
                q2.elems[1] * q1.elems[1] +
                q2.elems[2] * q1.elems[2]);
        this->elems[0] = q2.elems[3] * q1.elems[0] +
                q2.elems[0] * q1.elems[3] +
                q2.elems[1] * q1.elems[2] -
                q2.elems[2] * q1.elems[1];
        this->elems[1] = q2.elems[3] * q1.elems[1] +
                q2.elems[1] * q1.elems[3] +
                q2.elems[2] * q1.elems[0] -
                q2.elems[0] * q1.elems[2];
        this->elems[2] = q2.elems[3] * q1.elems[2] +
                q2.elems[2] * q1.elems[3] +
                q2.elems[0] * q1.elems[1] -
                q2.elems[1] * q1.elems[0];
    }

};

}

typedef core::Quater<SReal> Quat;
typedef core::Quater<double> Quatd;

}
