#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>
#include <assist/core/Context.h>

namespace assist::core::helper {




class XmlLoader {
public:

    static bool loadXML(const std::string & fn, Context *ctx, bool initAsynch = false);

    static bool loadView(const std::string & fn, Context* ctx);


    static bool saveXML(const std::string & fn,const Context* ctx);

    static bool saveView(const std::string & fn,const Context* ctx);

};

}
