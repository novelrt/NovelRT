// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT.Interop/Ecs/NrtEntityHandleVector.h>
#include <NovelRT.Interop/NrtErrorHandling.h>
#include <NovelRT/Ecs/Ecs.h>

#include <algorithm>
#include <vector>

using namespace NovelRT::Ecs;

extern "C"
{
    NrtEntityHandleVectorHandle Nrt_EntityHandleVector_Create()
    {
        return reinterpret_cast<NrtEntityHandleVectorHandle>(new std::vector<EntityHandle>());
    }

    NrtResult Nrt_EntityHandleVector_Insert(NrtEntityHandleVectorHandle vector, NrtEntityHandle entity)
    {
        if (vector == nullptr)
        {
            Nrt_setErrMsgIsNullInstanceProvidedInternal();
            return NRT_FAILURE_NULL_INSTANCE_PROVIDED;
        }

        reinterpret_cast<std::vector<EntityHandle>*>(vector)->emplace_back(entity);

        return NRT_SUCCESS;
    }

    NrtResult Nrt_EntityHandleVector_Remove(NrtEntityHandleVectorHandle vector, NrtEntityHandle entity)
    {
        if (vector == nullptr)
        {
            Nrt_setErrMsgIsNullInstanceProvidedInternal();
            return NRT_FAILURE_NULL_INSTANCE_PROVIDED;
        }

        auto vecPtr = reinterpret_cast<std::vector<EntityHandle>*>(vector);
        size_t lengthBefore = vecPtr->size();
        static_cast<void>(std::remove_if(vecPtr->begin(), vecPtr->end(),
                                         [=](EntityHandle val) { return val == static_cast<NovelRT::Atom>(entity); }));

        if (vecPtr->size() == lengthBefore)
        {
            return NRT_DATA_NOT_MODIFIED;
        }

        return NRT_SUCCESS;
    }

    NrtResult Nrt_EntityHandleVector_Destroy(NrtEntityHandleVectorHandle vector)
    {
        if (vector == nullptr)
        {
            Nrt_setErrMsgIsNullInstanceProvidedInternal();
            return NRT_FAILURE_NULL_INSTANCE_PROVIDED;
        }

        delete reinterpret_cast<std::vector<EntityHandle>*>(vector);

        return NRT_SUCCESS;
    }
}
