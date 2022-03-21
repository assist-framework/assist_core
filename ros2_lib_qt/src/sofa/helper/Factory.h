#pragma once

#include <string>
#include <stdio.h>
#include <stdlib.h>
#include <sstream>
#include <typeinfo>
#include <map>
#include <set>

namespace sofa {

namespace helper {

template<typename TKey, class TObject, typename TArgument>
class Factory {
public:
    typedef TObject* (*BASECREATOR)(const TArgument& arg);
    typedef TKey Key;
    typedef TObject Object;
    typedef TArgument Argument;
    typedef TObject* ObjectPtr;

    template<class T>
    static Object * create(const TArgument& arg) {
        T* ptr=NULL;
        return TObject::create(ptr,arg);
    }

    class RegisterObject {
    public :
        RegisterObject(const char * , bool) {}

        template<class Creator>
        inline void add(Creator /*c*/) {
            typedef typename Creator::InternalType T;
            Factory<TKey,TObject,TArgument>::registerObject(create<T>);
        }
    };

    ObjectPtr createAnyObject(TArgument arg) {
        for (auto it=m_registeredMap.cbegin();it!=m_registeredMap.end();it++) {
            ObjectPtr res = (*it)(arg);
            if (res != NULL) return res;
        }
        return TObject::create(arg);//default constructor
    }

    static Factory<TKey,TObject,TArgument> * getInstance() {
        static Factory<Key, Object, Argument> * instance = NULL;
        if (instance==NULL) instance = new Factory<Key, Object, Argument>();
        return instance;
    }

    static void registerObject(BASECREATOR c) {
        getInstance()->m_registeredMap.insert(c);
    }

private:
    std::set<BASECREATOR> m_registeredMap;
};

template<class FACTORY,class ADD_CLASS>
class Creator {
public:

    class InternalCreator {
    public:
        typedef InternalCreator InternalType;
    };

    template<class T>
    class TInternalCreator : public InternalCreator {
    public:
        typedef T InternalType;
    };

    Creator(const char * name, bool d) {
        typename FACTORY::RegisterObject reg(name,d);
        TInternalCreator<ADD_CLASS> res;
        reg.add(res);
    }
};

}

}
