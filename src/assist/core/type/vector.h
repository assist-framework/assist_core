#pragma once

#include <vector>
#include <iostream>
#include <set>

namespace std {




/// Read from an input stream
inline std::istream& operator >> ( std::istream& in, std::string & v )
{
    while (std::getline(in, v));
    return in;
}

/// Read from an input stream
template<class T>
inline std::istream& operator >> ( std::istream& in, std::vector<T> & v )
{
	std::vector<T> tempVec;
	T tempVal;

	while (!in.eof())
	{
		in >> tempVal;

		if(!in.fail())
			tempVec.push_back(tempVal);
        else break;
	}
	v = tempVec;
    return in;
}

//template<class T>
//inline std::istream& operator >> ( std::istream& in, std::set<T> & v )
//{
//    std::set<T> tempVec;
//    T tempVal;

//    while (!in.eof())
//    {
//        in >> tempVal;

//        if(!in.fail())
//            tempVec.insert(tempVal);
//    }
//    v = tempVec;
//    return in;
//}

/// Write to an output stream
template<class T>
inline std::ostream& operator << ( std::ostream& out, const std::vector<T> & v )
{
	for (unsigned i=0;i<v.size();i++)
	{
		out << v[i] ;
		if(i<(v.size()-1))
			out << " ";
	}
	return out;
}

/// String specialization
inline std::ostream& operator << ( std::ostream& out, const std::vector<std::string> & v )
{
	for (unsigned i=0;i<v.size();i++)
	{
		out << v[i] ;
		if(i<(v.size()-1))
			out << ", ";
	}
	return out;
}


inline std::istream& operator >> ( std::istream& in, std::vector<std::string> & v )
{
	std::vector<std::string> tempVec;
	std::string tempVal;

	while(std::getline(in, tempVal, ','))
	{
		tempVec.push_back(tempVal.substr(tempVal.find_first_not_of(" ")));
	}
	v = tempVec;
	return in;
}




//template<class T>
//inline std::ostream& operator << ( std::ostream& out, std::set<T> & v )
//{
////    for (unsigned i=0;i<v.size();i++)
////    {
////        out << v[i] ;
////        if(i<(v.size()-1))
////            out << " ";
////    }

//    auto it=v.cbegin();
//    while (it!=v.cend()) {
//        out << (*it);
//        it++;
//        if (it!=v.cend())
//            out << ", ";
//    }
//    return out;
//}


/// String specialization
inline std::ostream& operator << ( std::ostream& out, const std::set<std::string> & v )
{

    auto it=v.cbegin();
    while (it!=v.cend()) {
        out << (*it);
        it++;
        if (it!=v.cend())
            out << ", ";
    }

    return out;
}


inline std::istream& operator >> ( std::istream& in, std::set<std::string> & v )
{
    std::set<std::string> tempVec;
    std::string tempVal;

    while(std::getline(in, tempVal, ','))
    {
        std::string val = tempVal.substr(tempVal.find_first_not_of(" "));
        if (! val.empty()) tempVec.insert(val);
    }
    v = tempVec;
    return in;
}

}

namespace assist {

namespace core {

template<class T>
class vector : public std::vector<T> {
public :

    typedef T Data;

    vector() : std::vector<T>() {}

    vector(unsigned sz, T val) : std::vector<T>() {
        std::vector<T>::resize(sz,val);
    }

    /// Read from an input stream
    friend inline std::istream& operator >> ( std::istream& in, vector<T> & /*v*/ )
    {
        std::cerr << "ERROR friend inline std::istream& operator >> ( std::istream& in, helper::vector<T> & v ) is not implement in vector.h" << std::endl;
        return in;
    }

    /// Write to an output stream
    friend inline std::ostream& operator << ( std::ostream& out, const vector<T> & v )
    {
        for (unsigned i=0;i<v.size();i++) out << v[i] << " ";
        return out;
    }

    inline void fastResize(unsigned n) {
        std::vector<T>::resize(n);
    }
};



//template<class T>
//class set : public std::set<T> {
//public :

//    typedef T Data;

//    set() : std::set<T>() {}

//    /// Read from an input stream
//    friend inline std::istream& operator >> ( std::istream& in, set<T> & /*v*/ )
//    {
//        std::cerr << "ERROR friend inline std::istream& operator >> ( std::istream& in, helper::set<T> & v ) is not implemented in vector.h" << std::endl;
//        return in;
//    }

//    /// Write to an output stream
//    friend inline std::ostream& operator << ( std::ostream& out, const set<T> & v )
//    {
//        for (unsigned i=0;i<v.size();i++) out << v[i] << " ";
//        return out;
//    }
//};

}

}
