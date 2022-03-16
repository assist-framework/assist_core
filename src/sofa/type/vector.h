#pragma once

#include <vector>
#include <iostream>

namespace sofa {

namespace type {

template<class T>
class vector : public std::vector<T> {
public :

    typedef T Data;

    vector() : std::vector<T>() {}

    vector(unsigned sz, T val) : std::vector<T>() {
        std::vector<T>::resize(sz,val);
    }

    /// Read from an input stream
    friend inline std::istream& operator >> ( std::istream& in, type::vector<T> & /*v*/ )
    {
        std::cerr << "ERROR friend inline std::istream& operator >> ( std::istream& in, helper::vector<T> & v ) is not implement in vector.h" << std::endl;
        return in;
    }

    /// Write to an output stream
    friend inline std::ostream& operator << ( std::ostream& out, const type::vector<T> & v )
    {
        for (unsigned i=0;i<v.size();i++) out << v[i] << " ";
        return out;
    }

    inline void fastResize(unsigned n) {
        std::vector<T>::resize(n);
    }
};

}

}
