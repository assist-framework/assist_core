#include <iostream>
#include <ros2/flow/helper/XmlLoader.h>
#include <tinyxml.h>
#include <string>
#include <ros2/flow/helper/FileRepository.h>
#include <ros2/flow/helper/PluginRepository.h>
#include <ros2/flow/helper/Scheduler.h>
#include <regex>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/model/Links.h>

namespace ros2::flow::helper {




bool XmlLoader::loadXML(const std::string & filename,Context * ctx, bool initAsynch )
{
    TiXmlDocument doc;
    if (!doc.LoadFile(filename)) {
        std::cout << "cannot parse xml filename = " << filename << std::endl;
        return false;
    }

    ros2::flow::helper::FileRepository::setScenePath(filename);

    TiXmlElement * rootElement = doc.RootElement ();

    ctx->clear();

    //load plugins
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement() ) {
        // get the name attribute of student
        if (std::string(e->Value()) == std::string("RequiredPlugin")) {
            if(e->Attribute("plugin")==NULL) continue;
            ros2::flow::helper::PluginRepository::load_plugin(e->Attribute("plugin"));
        }
    }

    //First pass (creation of every node)
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement())
    {
        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

        if(std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
            ros2::flow::BaseObjectDescription arg;
            arg.className = "DataNode";
            if (e->Attribute("template")) arg.templateName = e->Attribute("template");

            for (const TiXmlAttribute * attr = e->FirstAttribute(); attr!=0; attr = attr->Next())
            {
                if (std::string(attr->Name()) == "template") continue;
                if (std::string(attr->Name()) == "value") continue;

                arg.setAttribute(attr->Name(),attr->Value());
            }

			flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(arg.getAttribute("name"),ctx->getData()); //Find corresponding data and connect

			if(!dataNode) //If the data doesn't already exist (might exist if plugin loading add data to the context)
			{
				flow::BaseNode *obj = ctx->createObject(&arg);
				if (obj == NULL)
				{
					std::cerr << "Error cannot create object with type " << arg.className << std::endl;
					continue;
				}
			}

        }
        else //It is a Task Node
        {
            ros2::flow::BaseObjectDescription arg;
            arg.className = e->Value();
            if (e->Attribute("template")) arg.templateName = e->Attribute("template");

            for (const TiXmlAttribute * attr = e->FirstAttribute(); attr!=0; attr = attr->Next())
            {
                if (std::string(attr->Name()) == "template") continue;
                if (std::string(attr->Name()) == "value") continue;

                arg.setAttribute(attr->Name(),attr->Value());
            }

            flow::BaseNode * obj = ctx->createObject(&arg);
            if (obj == NULL)
            {
                std::cerr << "Error cannot create object with type " << arg.className << std::endl;
                continue;
            }
        }
    }

    //Second pass (links creation)
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement())
    {
        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("DataNode")) continue;

        TaskNode * task = flow::utils::getObjectFromName(std::string( e->Attribute("name")),ctx->getTasks()) ;
        if(task)
        {
            for (TiXmlElement * l = e->FirstChildElement(); l != NULL; l = l->NextSiblingElement())
            {
                std::string linked = std::string( l->Attribute("linked"));

                BaseDataLinkIn*       dataLinkIn =  flow::utils::getObjectFromName(std::string( l->Attribute("name")),task->getInputLinks());
                BaseDataLinkOut*     dataLinkOut =  flow::utils::getObjectFromName(std::string( l->Attribute("name")),task->getOutputLinks());
                BaseDataLinkInOut* dataLinkInOut =  flow::utils::getObjectFromName(std::string( l->Attribute("name")),task->getInOutputLinks());
                if(dataLinkIn) //If it is an input link
                {
					std::string::size_type pointPose = linked.find('.');
					if( pointPose != std::string::npos) //If the linked node is an inout link
					{
						flow::TaskNode* taskTo = flow::utils::getObjectFromName(linked.substr(0,pointPose),ctx->getTasks()); //Find the owner of the linked inout link
						if(taskTo)
						{
							BaseDataLinkInOut* dataLinkInOut_To =  flow::utils::getObjectFromName(linked.substr(pointPose+1),taskTo->getInOutputLinks());
							if(dataLinkInOut_To && dataLinkIn->canConnect(dataLinkInOut_To)) dataLinkIn->connect(dataLinkInOut_To);

						}
					}
					else //If the linked node is a data
					{
						flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(linked,ctx->getData());
						if(dataNode && dataLinkIn->canConnect(dataNode)) dataLinkIn->connect(dataNode);
					}
                }
                else if(dataLinkOut) //If it is an output link
                {
                    flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(linked,ctx->getData()); //Find corresponding data and connect
                    if(dataNode && dataLinkOut->canConnect(dataNode)) dataLinkOut->connect(dataNode);
                }
                else if(dataLinkInOut) //If it is an inout link
                {
                    std::string::size_type pointPose = linked.find('.');
                    if( pointPose != std::string::npos) //If the linked node is another inout link
                    {
                        flow::TaskNode* taskTo = flow::utils::getObjectFromName(linked.substr(0,pointPose),ctx->getTasks()); //Find the owner of the linked inout link
                        if(taskTo)
                        {
                            BaseDataLinkInOut* dataLinkInOut_To =  flow::utils::getObjectFromName(linked.substr(pointPose+1),taskTo->getInOutputLinks());
							if(dataLinkInOut && dataLinkInOut->canConnect(dataLinkInOut_To)) dataLinkInOut->connect(dataLinkInOut_To);

                        }
                    }
                    else //If the linked node is a data
                    {
                        flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(linked,ctx->getData());
						if(dataNode && dataLinkInOut->canConnect(dataNode)) dataLinkInOut->connect(dataNode);
                    }
                }
            }
        }
    }

    //Last pass to initialize the datas
    for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement())
    {
        if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;
        if (std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
        {
			std::string dataName = std::string( e->Attribute("name"));

            flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(dataName,ctx->getData());
            if(dataNode->loadValue() && e->Attribute("value"))
				dataNode->setValueString(e->Attribute("value"));
        }
    }


	if(initAsynch)
	{    //may need to be init asynch to avoid segfault for openGL components coming from sofa
		ros2::flow::helper::Scheduler::executeAsync(
		[ctx]()
		{
			for (auto taskIt = ctx->getTasks().begin(); taskIt != ctx->getTasks().end(); ++taskIt)
			{
				(*taskIt)->init();
			}
		});
	}
	else
	{
		for (auto taskIt = ctx->getTasks().begin(); taskIt != ctx->getTasks().end(); ++taskIt)
		{
			(*taskIt)->init();
		}
	}
    return loadView(filename + ".view",ctx);
}

bool XmlLoader::loadView(const std::string & filename,Context * ctx)
{

	TiXmlDocument doc;
	if (!doc.LoadFile(filename)) {
		std::cout << "cannot parse view filename = " << filename << std::endl;
		return false;
	}

	TiXmlElement * rootElement = doc.RootElement ();
	//Last pass to initialize the datas
	for (TiXmlElement * e = rootElement->FirstChildElement(); e != NULL; e = e->NextSiblingElement())
	{
		if (std::string(e->Value()) == std::string("RequiredPlugin")) continue;

		if (std::string(e->Value()) == std::string("Context")) //Context
		{
			ctx->internalData().setXmlElements(*e);
		}
		else if (std::string(e->Value()) == std::string("DataNode")) //If it is a DataNode
		{
			std::string dataName = std::string( e->Attribute("name"));

			flow::BaseDataNode* dataNode = flow::utils::getObjectFromName(dataName,ctx->getData());
			if(dataNode)
				dataNode->internalData().setXmlElements(*e);
			else
				std::cout<<"XmlLoader ERROR : could not find data "<<dataName<<" while loading the view."<<std::endl;
		}
		else //Task node
		{
			std::string dataName = std::string( e->Attribute("name"));

			TaskNode * task = flow::utils::getObjectFromName(dataName,ctx->getTasks()) ;
			if(task)
				task->internalData().setXmlElements(*e);
			else
				std::cout<<"XmlLoader ERROR : could not find task "<<dataName<<" while loading the view."<<std::endl;

		}

	}

	return true;

}

bool XmlLoader::saveXML(const std::string & filename, const Context *ctx) {

    std::cout <<"Saving xml in : "<<filename<<" ..."<<std::endl;

    TiXmlDocument xmlDoc;

    TiXmlElement node("Node");


    auto datas = ctx->getData();
    auto tasks = ctx->getTasks();

    //plugins
    std::set<std::string> plugins;
    ros2::flow::helper::PluginRepository::getLoadedPlugins(plugins);

    for (auto it=plugins.cbegin();it!=plugins.cend();it++) {
        TiXmlElement plugin("RequiredPlugin");
        plugin.SetAttribute("plugin",it->c_str());
        node.InsertEndChild(plugin);
    }

    //First we export datas
    for (auto it=datas.cbegin();it!=datas.cend();it++) {
        BaseDataNode * object = *it;

        TiXmlElement component("DataNode");

		for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
            auto d = (*itd);

            component.SetAttribute(d->getName(), d->getValueString());
        }

        if (! object->getTemplateName().empty())
            component.SetAttribute("template", object->getTemplateName().c_str());
		if(object->saveValue())
        	component.SetAttribute("value",object->getValueString());


        node.InsertEndChild(component);
    }

    //Then we export task
    for (auto it=tasks.cbegin();it!=tasks.cend();it++) {
        TaskNode * object = *it;
        TiXmlElement component(object->getClassName());

        for (auto itd=object->getParams().cbegin();itd!=object->getParams().cend();itd++) {
            auto d = (*itd);

            component.SetAttribute(d->getName(), d->getValueString());
        }



        //Do input links
        for (auto itd=object->getInputLinks().cbegin();itd!=object->getInputLinks().cend();itd++) {
            auto d = (*itd);
            TiXmlElement inputLink("InputLink");

            inputLink.SetAttribute("name", d->getName());

            if(!(d->isConnected()))
            {
                inputLink.SetAttribute("linked","~");
            }
            else
            {
                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                if( dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked())) //Optimization to avoid doing all the dynamic casts
                    inputLink.SetAttribute("linked",dataNodePtr->getName());
                else if( dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked())) //Optimization to avoid doing all the dynamic casts
                    inputLink.SetAttribute("linked",dataLinkInOutPtr->getOwner()->getName() + "." + dataLinkInOutPtr->getName());
                else
                    inputLink.SetAttribute("linked","~");
            }
            component.InsertEndChild(inputLink);
        }

        //Do output links
        for (auto itd=object->getOutputLinks().cbegin();itd!=object->getOutputLinks().cend();itd++) {
            auto d = (*itd);
            TiXmlElement inputLink("OutputLink");

            inputLink.SetAttribute("name", d->getName());

            if(!(d->isConnected()))
            {
                inputLink.SetAttribute("linked","~");
            }
            else
            {
                BaseDataNode* dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked());
                if( dataNodePtr)
                    inputLink.SetAttribute("linked",dataNodePtr->getName());
                else
                    inputLink.SetAttribute("linked","~");

            }
            component.InsertEndChild(inputLink);
        }


        //Do output links
        for (auto itd=object->getInOutputLinks().cbegin();itd!=object->getInOutputLinks().cend();itd++) {
            auto d = (*itd);
            TiXmlElement inputLink("InOutLink");

            inputLink.SetAttribute("name", d->getName());

            if(!(d->isConnected()))
            {
                inputLink.SetAttribute("linked","~");
            }
            else
            {
                BaseDataNode* dataNodePtr;
                BaseDataLinkInOut* dataLinkInOutPtr;
                if( dataNodePtr = dynamic_cast<BaseDataNode*>(d->getLinked()) ) //Optimization to avoid doing all the dynamic casts
                    inputLink.SetAttribute("linked",dataNodePtr->getName());
                else if( dataLinkInOutPtr = dynamic_cast<BaseDataLinkInOut*>(d->getLinked()) ) //Optimization to avoid doing all the dynamic casts
                    inputLink.SetAttribute("linked",dataLinkInOutPtr->getOwner()->getName() + "." + dataLinkInOutPtr->getName());
                else
                    inputLink.SetAttribute("linked","~");

            }
            component.InsertEndChild(inputLink);
        }

        node.InsertEndChild(component);
    }


    TiXmlDeclaration decl( "1.0", "", "" );
    xmlDoc.InsertEndChild(decl);
    xmlDoc.InsertEndChild(node);
    if (! xmlDoc.SaveFile(filename))
    {
        std::cout << "WARNING : Failed to save xml file ! "<<std::endl;
        return false;
    }

    std::cout << "Xml saving complete ! "<<std::endl;
    ros2::flow::helper::FileRepository::setScenePath(filename);

    return true;
}

bool saveNodeInternalData(const InternalDataContainer&  IDC ,TiXmlElement& globalXmlElem,TiXmlElement& currXmlElem)
{


	bool hasParametricInternalData = false;

	for (auto itd=IDC.cbegin();itd!=IDC.cend();itd++)
	{
		std::shared_ptr<InternalDataContainer::InternalData> d = (*itd).second;

		InternalDataWithParams *intDataWithParams = dynamic_cast<InternalDataWithParams *>(d.get());

		//If internal data is parametric, then it is meaningful to save it;
		if (intDataWithParams)
		{
			hasParametricInternalData = true;

			TiXmlElement internalDataXml(intDataWithParams->getName());

			for (auto itdp = intDataWithParams->getParams().cbegin(); itdp != intDataWithParams->getParams().cend(); itdp++)
				internalDataXml.SetAttribute((*itdp)->getName(), (*itdp)->getValueString());

			currXmlElem.InsertEndChild(internalDataXml);
		}


	}

	//Save back all the unused XML elements
	for (const TiXmlElement * e = IDC.getXmlElements().FirstChildElement(); e != NULL; e = e->NextSiblingElement())
	{
		hasParametricInternalData  = true;
		currXmlElem.InsertEndChild(*e);
	}

	//If there have been parametrincInternalData, push the node
	if(hasParametricInternalData)
	{
		globalXmlElem.InsertEndChild(currXmlElem);
	}
	return hasParametricInternalData;
}

bool XmlLoader::saveView(const std::string & filename, const Context *ctx)
{

    std::cout << "Saving view in : " << filename << " ... " << std::endl;

    TiXmlDocument xmlDoc;

    TiXmlElement node("Node");

    auto datas = ctx->getData();
    auto tasks = ctx->getTasks();

	//Save context
	TiXmlElement elem("Context");
	saveNodeInternalData(ctx->internalData() ,node,elem);


    //First we export datas
    for (auto it=datas.cbegin();it!=datas.cend();it++)
	{
		TiXmlElement elem("DataNode");
		elem.SetAttribute("name", (*it)->getName());

		saveNodeInternalData((*it)->internalData() ,node,elem);
	}
    //Then we export task
    for (auto it=tasks.cbegin();it!=tasks.cend();it++)
    {
		TiXmlElement elem((*it)->getClassName());
		elem.SetAttribute("name", (*it)->getName());

		saveNodeInternalData((*it)->internalData() ,node,elem);
    }


    TiXmlDeclaration decl( "1.0", "", "" );
    xmlDoc.InsertEndChild(decl);
    xmlDoc.InsertEndChild(node);
    if (! xmlDoc.SaveFile(filename))
    {
        std::cout << "WARNING : Failed to save view file ! "<<std::endl;
        return false;
    }

    std::cout << "View saving complete ! "<<std::endl;

	return true;
}

}
