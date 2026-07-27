#pragma once

#include <utility>

namespace std
{
	template<class T1, class T2>
	inline std::istream& operator >> ( std::istream& in, std::pair<T1, T2> & v )
	{
		in >> v.first;
		in >> v.second;

		return in;
	}

/// Write to an output stream
	template<class T1, class T2>
	inline std::ostream& operator << ( std::ostream& out, const std::pair<T1, T2> & v )
	{
		out << v.first;
		out << v.second;

		return out;
	}




	inline std::istream& operator >> ( std::istream& in, std::pair<std::string,std::string> & v )
	{
		std::string tempVal;

		std::getline(in, tempVal, '|');
		v.first = tempVal.substr(tempVal.find_first_not_of(" "));

		std::getline(in, tempVal);
		v.second = tempVal.substr(tempVal.find_first_not_of(" "));

		return in;
	}

/// Write to an output stream
	inline std::ostream& operator << ( std::ostream& out, const std::pair<std::string,std::string> & v )
	{
		out << v.first;
		out << " | ";
		out << v.second;

		return out;
	}
}