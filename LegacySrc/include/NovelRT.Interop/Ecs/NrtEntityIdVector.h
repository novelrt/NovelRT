// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#ifndef NOVELRT_INTEROP_ECS_ENTITYIDVECTOR_H
#define NOVELRT_INTEROP_ECS_ENTITYIDVECTOR_H

#include "../NrtTypedefs.h"

#ifdef __cplusplus
extern "C"
{
#endif

    NrtEntityHandleVectorHandle Nrt_EntityHandleVector_Create();

    NrtResult Nrt_EntityHandleVector_Insert(NrtEntityHandleVectorHandle vector, NrtEntityHandle entity);

    NrtResult Nrt_EntityHandleVector_Remove(NrtEntityHandleVectorHandle vector, NrtEntityHandle entity);

    NrtResult Nrt_EntityHandleVector_Destroy(NrtEntityHandleVectorHandle vector);

#ifdef __cplusplus
};
#endif

#endif // NOVELRT_INTEROP_ECS_ENTITYIDVECTOR_H
