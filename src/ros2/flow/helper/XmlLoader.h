#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>
#include <ros2/flow/Context.h>

namespace ros2::flow::helper {

template<class T>
inline T * getObjectFromName(std::string name,const std::set<T *> & ctx) {
	for (auto it=ctx.cbegin();it!=ctx.cend();it++) {
		if ((*it)->getName() == name) return (*it);
	}
	return NULL;
}


class XmlLoader {
public:

    static bool loadXML(const std::string & fn, Context *ctx);

    static bool loadView(const std::string & fn, Context* ctx);


    static bool saveXML(const std::string & fn,const Context* ctx);

    static bool saveView(const std::string & fn,const Context* ctx);

};

}
