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
