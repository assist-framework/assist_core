#pragma once

#include <string>
#include <vector>
#include <set>
#include <filesystem>
#include <map>
#include <assist/core/Context.h>
#include <tinyxml.h>

namespace assist::core::helper {




class XmlLoader {
public:

    static bool loadXML(const std::string & fn, Context *ctx, bool initAsynch = false);

    static void createNodesFromXML(TiXmlElement * rootElement, Context *ctx);

    static void createLinksFromXML(TiXmlElement * rootElement, Context *ctx);

    static void initializeDataFromXML(TiXmlElement * rootElement, Context *ctx);

    static bool loadView(const std::string & fn, Context* ctx);


    static bool saveXML(const std::string & fn,const Context* ctx);

	static void saveContextToXML(TiXmlElement * node,const  Context *ctx);

    static bool saveView(const std::string & fn,const Context* ctx);

	static void saveContextViewToXML(TiXmlElement * node,const  Context *ctx);


};

}
