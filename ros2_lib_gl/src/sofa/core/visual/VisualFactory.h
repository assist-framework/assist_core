#pragma once

#include <sofa/core/visual/VisualModel.h>
#include <sofa/core/objectmodel/Data.h>

namespace sofa::core::visual {

class VisualFactory {
public:

    class Creator {
    public:

        typedef std::function<bool(sofa::core::objectmodel::BaseObject * )> CAST_FUNCT;
        typedef std::function<core::visual::VisualModel::SPtr(sofa::core::objectmodel::BaseObject * )> CREATE_FUNCT;

        Creator(CAST_FUNCT ca,CREATE_FUNCT cr)
        : cast(ca)
        , create(cr) {}

        CAST_FUNCT cast;
        CREATE_FUNCT create;
    };

    static VisualFactory * getFactory();

    class RegisterClass {
    public:
        template<class SOFA_OBJECT>
        static bool canCreate(sofa::core::objectmodel::BaseObject * obj) {
            return dynamic_cast<SOFA_OBJECT*>(obj)!=NULL;
        }

        template<class SOFA_OBJECT,class VISUAL_OBJECT>
        static core::visual::VisualModel::SPtr create(sofa::core::objectmodel::BaseObject * obj) {
            return core::visual::VisualModel::SPtr(new VISUAL_OBJECT((SOFA_OBJECT*) obj));
        }

        template<class SOFA_OBJECT,class VISUAL_OBJECT>
        static RegisterClass add() {
            std::cout << "FACTORY ADDR = " << getFactory() << std::endl;
            std::cout << "I REGISTER " << typeid(SOFA_OBJECT).name() << " with " << typeid(VISUAL_OBJECT).name() << std::endl;

            getFactory()->m_creators.push_back(Creator(std::bind(&RegisterClass::canCreate<SOFA_OBJECT>,std::placeholders::_1),
                                                       std::bind(&RegisterClass::create<SOFA_OBJECT,VISUAL_OBJECT>,std::placeholders::_1)));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static core::visual::VisualModel::SPtr create(sofa::core::objectmodel::BaseObject * obj) {
        std::cout << "FACTORY ADDR = " << getFactory() << std::endl;
        std::cout << "CREATOR SIZE" << getFactory()->m_creators.size() << std::endl;
        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i].cast(obj))
                return getFactory()->m_creators[i].create(obj);
        }
        std::cout << "I CANNOT FIND A VISUAL MODEL FOR " << obj->getClassName() << std::endl;
        return NULL;
    }

private:
    std::vector<Creator> m_creators;

    VisualFactory() {}
};

}
