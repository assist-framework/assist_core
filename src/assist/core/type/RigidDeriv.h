#pragma once

#include <assist/core/type/Vec.h>
#include <assist/core/type/vector.h>
#include <assist/core/type/Mat.h>
#include <assist/core/type/Quat.h>
#include <cmath>


// ///// Recovered from SOFA : sofa/defaulttype/RigidDeriv.h ///// //

namespace assist
{

namespace core
{

template<int N, typename real>
class RigidDeriv;

template<typename real>
class RigidDeriv<3, real>
{
public:
    typedef real value_type;
    typedef uint32_t Size;
    typedef real Real;
    typedef Vec<3,Real> Pos;
    typedef Vec<3,Real> Rot;
    typedef Vec<3,Real> Vec3;
    typedef Vec<6,Real> VecAll;

protected:
    Vec3 vCenter;
    Vec3 vOrientation;

public:
//    friend class RigidCoord<3, real>;

    constexpr RigidDeriv()
    {
        clear();
    }

    explicit constexpr RigidDeriv(NoInit)
        : vCenter(NOINIT)
        , vOrientation(NOINIT)
    {

    }

    constexpr RigidDeriv(const Vec3& velCenter, const Vec3& velOrient)
        : vCenter(velCenter), vOrientation(velOrient)
    {}

    template<typename real2>
    constexpr RigidDeriv(const RigidDeriv<3, real2>& c)
        : vCenter(c.getVCenter()), vOrientation(c.getVOrientation())
    {}

    template<typename real2>
    constexpr RigidDeriv(const Vec<6, real2>& v)
        : vCenter(Vec<3, real2>(v.data())), vOrientation(Vec<3, real2>(v.data() + 3))
    {}

    template<typename real2>
    constexpr RigidDeriv(const real2* ptr)
        : vCenter(ptr), vOrientation(ptr + 3)
    {
    }

    constexpr void clear()
    {
        vCenter.clear();
        vOrientation.clear();
    }

    template<typename real2>
    constexpr void operator=(const RigidDeriv<3, real2>& c)
    {
        vCenter = c.getVCenter();
        vOrientation = c.getVOrientation();
    }

    template<typename real2>
    constexpr void operator=(const Vec<3, real2>& v)
    {
        vCenter = v;
    }

    template<typename real2>
    constexpr void operator=(const Vec<6, real2>& v)
    {
        vCenter = v;
        vOrientation = Vec<3, real2>(v.data() + 3);
    }

    constexpr void operator+=(const RigidDeriv& a)
    {
        vCenter += a.vCenter;
        vOrientation += a.vOrientation;
    }

    constexpr void operator-=(const RigidDeriv& a)
    {
        vCenter -= a.vCenter;
        vOrientation -= a.vOrientation;
    }

    constexpr RigidDeriv<3, real> operator+(const RigidDeriv<3, real>& a) const
    {
        RigidDeriv d;
        d.vCenter = vCenter + a.vCenter;
        d.vOrientation = vOrientation + a.vOrientation;
        return d;
    }

    template<typename real2>
    constexpr void operator*=(real2 a)
    {
        vCenter *= a;
        vOrientation *= a;
    }

    template<typename real2>
    constexpr void operator/=(real2 a)
    {
        vCenter /= a;
        vOrientation /= a;
    }



    constexpr RigidDeriv<3, real> operator-() const
    {
        return RigidDeriv(-vCenter, -vOrientation);
    }

    constexpr RigidDeriv<3, real> operator-(const RigidDeriv<3, real>& a) const
    {
        return RigidDeriv<3, real>(this->vCenter - a.vCenter, this->vOrientation - a.vOrientation);
    }


    /// dot product, mostly used to compute residuals as sqrt(x*x)
    constexpr Real operator*(const RigidDeriv<3, real>& a) const
    {
        return vCenter[0] * a.vCenter[0] + vCenter[1] * a.vCenter[1] + vCenter[2] * a.vCenter[2]
            + vOrientation[0] * a.vOrientation[0] + vOrientation[1] * a.vOrientation[1]
            + vOrientation[2] * a.vOrientation[2];
    }


    /// Euclidean norm
    real norm() const
    {
        return rsqrt(vCenter * vCenter + vOrientation * vOrientation);
    }


    constexpr Vec3& getVCenter() { return vCenter; }
    constexpr Vec3& getVOrientation() { return vOrientation; }
    constexpr const Vec3& getVCenter() const { return vCenter; }
    constexpr const Vec3& getVOrientation() const { return vOrientation; }

    constexpr Vec3& getLinear() { return vCenter; }
    constexpr  const Vec3& getLinear() const { return vCenter; }
    constexpr Vec3& getAngular() { return vOrientation; }
    constexpr const Vec3& getAngular() const { return vOrientation; }

    constexpr VecAll getVAll() const
    {
        return VecAll(vCenter, vOrientation);
    }

    /// Velocity at point p, where p is the offset from the origin of the frame, given in the same coordinate system as the velocity of the origin.
    constexpr Vec3 velocityAtRotatedPoint(const Vec3& p) const
    {
        return vCenter - cross(p, vOrientation);
    }

    /// write to an output stream
    inline friend std::ostream& operator << (std::ostream& out, const RigidDeriv<3, real>& v)
    {
        out << v.vCenter << " " << v.vOrientation;
        return out;
    }
    /// read from an input stream
    inline friend std::istream& operator >> (std::istream& in, RigidDeriv<3, real>& v)
    {
        in >> v.vCenter >> v.vOrientation;
        return in;
    }

    /// Compile-time constant specifying the number of scalars within this vector (equivalent to the size() method)
    static constexpr Size total_size = 6;

    /// Compile-time constant specifying the number of dimensions of space (NOT equivalent to total_size for rigids)
    static constexpr Size spatial_dimensions = 3;

    constexpr real* ptr() { return vCenter.ptr(); }
    constexpr const real* ptr() const { return vCenter.ptr(); }

    static constexpr Size size() { return 6; }

    /// Access to i-th element.
    constexpr real& operator[](Size i)
    {
        if (i < 3)
            return this->vCenter(i);
        else
            return this->vOrientation(i - 3);
    }

    /// Const access to i-th element.
    constexpr const real& operator[](Size i) const
    {
        if (i < 3)
            return this->vCenter(i);
        else
            return this->vOrientation(i - 3);
    }

    /// @name Tests operators
    /// @{

    constexpr bool operator==(const RigidDeriv<3, real>& b) const
    {
        return vCenter == b.vCenter && vOrientation == b.vOrientation;
    }

    constexpr bool operator!=(const RigidDeriv<3, real>& b) const
    {
        return vCenter != b.vCenter || vOrientation != b.vOrientation;
    }

    /// @}

};

template<typename real, typename real2>
constexpr RigidDeriv<3,real> operator*(RigidDeriv<3, real> r, real2 a)
{
    r*=a;
    return r;
}

template<typename real, typename real2>
constexpr RigidDeriv<3,real> operator/(RigidDeriv<3, real> r,real2 a)
{
    r/=a;
    return r;
}

template<int N,typename T>
constexpr typename RigidDeriv<N,T>::Pos& getLinear(RigidDeriv<N,T>& v)
{
    return v.getLinear();
}

template<int N, typename T>
constexpr const typename RigidDeriv<N,T>::Pos& getLinear(const RigidDeriv<N,T>& v)
{
    return v.getLinear();
}

template<int N, typename T>
constexpr typename RigidDeriv<N,T>::Rot& getAngular(RigidDeriv<N,T>& v)
{
    return v.getAngular();
}

template<int N, typename T>
constexpr const typename RigidDeriv<N,T>::Rot& getAngular(const RigidDeriv<N,T>& v)
{
    return v.getAngular();
}

template<int N,typename T>
constexpr typename RigidDeriv<N,T>::Pos& getVCenter(RigidDeriv<N,T>& v)
{
    return v.getLinear();
}

template<int N, typename T>
constexpr const typename RigidDeriv<N,T>::Pos& getVCenter(const RigidDeriv<N,T>& v)
{
    return v.getLinear();
}

template<int N, typename T>
constexpr typename RigidDeriv<N,T>::Rot& getVOrientation(RigidDeriv<N,T>& v)
{
    return v.getAngular();
}

template<int N, typename T>
constexpr const typename RigidDeriv<N,T>::Rot& getVOrientation(const RigidDeriv<N,T>& v)
{
    return v.getAngular();
}

/// Velocity at point p, where p is the offset from the origin of the frame, given in the same coordinate system as the velocity of the origin.
template<typename T, typename R>
constexpr Vec<3,T> velocityAtRotatedPoint(const RigidDeriv<3,R>& v, const Vec<3,T>& p)
{
    return getLinear(v) + cross( getAngular(v), p );
}



} // namespace core

typedef core::RigidDeriv<3,double> RigidDeriv3d;
typedef core::RigidDeriv<3,float> RigidDeriv3f;

} // namespace assist
