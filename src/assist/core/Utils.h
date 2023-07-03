#pragma once

#include <string>
#include <vector>
#include <set>
#include <iostream>

#include <memory>
#include <cxxabi.h>

namespace assist::core::utils {

template<class T>
bool canCast(const std::type_info & p)
{
	static int s_buffer_upcast_tmp[32];

	const std::type_info & info = typeid(T);
	const __cxxabiv1::__class_type_info * abi_type = dynamic_cast<const __cxxabiv1::__class_type_info*>(&info);

	if (abi_type)
		return p.__do_upcast(abi_type,
							 (void**)&s_buffer_upcast_tmp);
	else
		return p == typeid(T);
}

template<class T>
inline std::shared_ptr<T> getObjectFromName(std::string name,const std::set<std::shared_ptr<T> > & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}

template<class T>
inline T * getObjectFromName(std::string name,const std::set<T *> & ctx) {
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if ((*it)->getName() == name) return (*it);
    }
    return NULL;
}

template<class Obj, class T>
inline Obj * getObjectFromTemplate(const std::set<T *> & ctx) {
    Obj* test;
    for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
        if (test = dynamic_cast<Obj*>(*it)) return test;
    }
    return NULL;
}

}
