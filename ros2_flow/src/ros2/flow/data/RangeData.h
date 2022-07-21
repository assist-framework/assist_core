#pragma once

#include <ros2/flow/BaseObject.h>
#include <ros2/flow/data/DataCallback.h>
#include <ros2/flow/type/fixed_array.h>

namespace ros2::flow {

template <int C, class T>
class TRange {
public:
    typedef fixed_array<T, C> Value;

    TRange(const Value & val = Value(), T max = 255, T min = 0, T interval = 1)
    : m_max(max), m_min(min), m_val(val), m_interval(interval) {
        for (unsigned i=0;i<C;i++) setVal(i,val[i]);
    }

    friend std::istream& operator>>(std::istream& in, TRange& t) {
        for (unsigned i=0;i<C;i++) in >> t.m_val[i];
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator<<(std::ostream& out, const TRange& t) {
        for (unsigned i=0;i<C;i++) out << t.m_val[i] << " ";
        return out;
    }

    T operator[](int i) const {
        return m_val[i];
    }

    void setVal(int i, T v) {
        if (v < m_min) v = m_min;
        else if (v > m_max) v = m_max;
        m_val[i] = v;
    }

    void setMin( T v) {
        m_min = v;
        for(unsigned i=0; i<C; ++i)
        {
            if(m_val[i]<m_min) m_val[i] = m_min;
        }
    }

    void setMax( T v) {
        m_max = v;
        for(unsigned i=0; i<C; ++i)
        {
            if(m_val[i]>m_max) m_val[i] = m_max;
        }
    }

    T min() const { return m_min; }

    T max() const { return m_max; }

    T interval() const { return m_interval; }

protected:
    T m_max, m_min;
    Value m_val;
    T m_interval;
};

template <class T>
class TRange<1,T> {
   public:
    TRange(T val = 0, T max = 255, T min = 0, int interval = 1) : m_max(max), m_min(min), m_val(val), m_interval(interval) {}

    void setVal(T v) {
        if (v < m_min)
            v = m_min;
        else if (v > m_max)
            v = m_max;

        m_val = v;
    }

    double getValue() const { return m_val; }

    operator double() const { return getValue(); }

    T operator=(T v) {
        setVal(v);
        return m_val;
    }

    T operator=(unsigned v) {
        setVal(v);
        return m_val;
    }

    bool inc() {
        if (m_val >= m_max) return false;
        m_val += m_interval;
        return true;
    }

    T min() const { return m_min; }

    T max() const { return m_max; }

    T interval() const { return m_interval; }

    void setInterval(T min, T max, int interval) const {
        m_min      = min;
        m_max      = max;
        m_interval = interval;
    }

    friend std::istream& operator>>(std::istream& in, TRange<1,T>& t) {
        in >> t.m_val;
        return in;
    }

    /// Write to an output stream
    friend std::ostream& operator<<(std::ostream& out, const TRange<1,T>& t) {
        out << t.m_val;
        return out;
    }

    T operator[](int /*i*/) const { return m_val; }

    void setVal(int /*i*/, T v) {
        if (v < m_min)
            v = m_min;
        else if (v > m_max)
            v = m_max;

        m_val = v;
    }

   protected:
    mutable T m_max, m_min;
    T m_val;
    mutable T m_interval;
};

typedef TRange<1,double> Range;
typedef TRange<1,double> Range1;
typedef TRange<1,int> intRange1;
typedef TRange<2,double> Range2;
typedef TRange<2,int> intRange2;
typedef TRange<3,double> Range3;

}
