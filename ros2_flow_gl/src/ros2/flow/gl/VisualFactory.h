#pragma once

#include <ros2/flow/gl/VisualModel.h>
#include <ros2/flow/data/Data.h>
#include <ros2/flow/ObjectFactory.h>
#include <ros2/flow/Context.h>

namespace ros2::flow::gl {

class VisualFactory {
public:

    class Creator {
    public:

        typedef std::function<bool(BaseObject * )> CAST_FUNCT;
        typedef std::function<BaseVisualModel::SPtr(BaseObject * )> CREATE_FUNCT;

        Creator(CAST_FUNCT ca,CREATE_FUNCT cr)
        : cast(ca)
        , create(cr) {}

        CAST_FUNCT cast;
        CREATE_FUNCT create;
    };

    static VisualFactory * getFactory();

    class RegisterClass {
    public:
        template<class OBJECT>
        static bool canCreate(BaseObject * obj) {
            return dynamic_cast<OBJECT*>(obj)!=NULL;
        }

        template<class OBJECT,class VISUAL_OBJECT>
        static BaseVisualModel::SPtr create(BaseObject * obj) {
            return New<VISUAL_OBJECT>((OBJECT*) obj);
        }

        template<class OBJECT,class VISUAL_OBJECT>
        static RegisterClass add() {
            getFactory()->m_creators.push_back(Creator(std::bind(&RegisterClass::canCreate<OBJECT>,std::placeholders::_1),
                                                       std::bind(&RegisterClass::create<OBJECT,VISUAL_OBJECT>,std::placeholders::_1)));
            return RegisterClass();
        }

        operator int() { return 0; }
    };

    static BaseVisualModel::SPtr create(BaseObject * o) {
        BaseObject::SPtr obj = Context::getRootContext()->getSPtr(o);

        if (BaseVisualModel::SPtr visual_sptr = std::dynamic_pointer_cast<BaseVisualModel>(obj)) return visual_sptr;

        for (unsigned i=0;i<getFactory()->m_creators.size();i++) {
            if (getFactory()->m_creators[i].cast(obj.get()))
                return getFactory()->m_creators[i].create(obj.get());
        }

        return NULL;
    }

private:
    std::vector<Creator> m_creators;

    VisualFactory() {}
};

}
