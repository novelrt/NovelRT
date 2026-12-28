#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Ecs/Graphics/Components/BuiltCommandList.hpp>
#include <NovelRT/Ecs/Graphics/Components/Camera.hpp>
#include <NovelRT/Ecs/Graphics/Components/RenderPass.hpp>
#include <NovelRT/Ecs/Graphics/Components/Sprite.hpp>
#include <NovelRT/Ecs/Graphics/Components/SpriteLoadRequest.hpp>
#include <NovelRT/Ecs/Graphics/Components/TrackedSemaphore.hpp>
#include <NovelRT/Ecs/Graphics/Components/Viewport.hpp>

#include <NovelRT/Ecs/Catalogue.hpp>
#include <NovelRT/Ecs/ComponentBuffer.hpp>
#include <NovelRT/Ecs/ComponentView.hpp>
#include <NovelRT/Ecs/Components/TransformComponent.hpp>
#include <NovelRT/Ecs/EntityGraphView.hpp>
#include <NovelRT/Ecs/IEcsSystem.hpp>
#include <NovelRT/Ecs/SparseSet.hpp>

#include <NovelRT/Graphics/GraphicsBuffer.hpp>
#include <NovelRT/Graphics/GraphicsCmdList.hpp>
#include <NovelRT/Graphics/GraphicsContext.hpp>
#include <NovelRT/Graphics/GraphicsDevice.hpp>
#include <NovelRT/Graphics/GraphicsMemoryAllocator.hpp>
#include <NovelRT/Graphics/GraphicsPipelineInput.hpp>
#include <NovelRT/Graphics/GraphicsPipelineInputElement.hpp>
#include <NovelRT/Graphics/GraphicsPipelineResource.hpp>
#include <NovelRT/Graphics/GraphicsPipelineResourceKind.hpp>
#include <NovelRT/Graphics/GraphicsResourceMemoryRegion.hpp>
#include <NovelRT/Graphics/GraphicsSemaphore.hpp>

#include <NovelRT/Graphics/NullGraphicsBackend.hpp>

#include <NovelRT/Maths/GeoMatrix4x4F.hpp>
#include <NovelRT/Maths/GeoVector3F.hpp>

#include <NovelRT/ResourceManagement/Desktop/DesktopResourceLoader.hpp>

#include <NovelRT/Utilities/Memory.hpp>
#include <NovelRT/Utilities/ObjectPool.hpp>

#include <tbb/mutex.h>

#include <cstddef>
#include <memory>
#include <mutex>
#include <optional>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace NovelRT::Ecs::Graphics
{
    template<typename TGraphicsBackend>
    class SpriteRendererSystem final : public NovelRT::Ecs::IEcsSystem
    {
    public:
        struct SpritePass
        {
            std::shared_ptr<NovelRT::Graphics::GraphicsRenderPass<TGraphicsBackend>> RenderPass;
            Components::RenderPassId RenderPassId;
        };

    private:
        using TextureRegionPtr = std::shared_ptr<
            NovelRT::Graphics::GraphicsResourceMemoryRegion<NovelRT::Graphics::GraphicsTexture, TGraphicsBackend>>;

        using BufferRegionInnerType =
            NovelRT::Graphics::GraphicsResourceMemoryRegion<NovelRT::Graphics::GraphicsBuffer, TGraphicsBackend>;

        using BufferRegionPtr = std::shared_ptr<BufferRegionInnerType>;

        struct SpritePushConstant
        {
            Maths::GeoMatrix4x4F Model;
            Maths::GeoVector4F TintColour;
        };

        struct CameraConstantBuffer
        {
            Maths::GeoMatrix4x4F View;
            Maths::GeoMatrix4x4F Projection;
        };

        struct SpriteVertexShaderInputs
        {
            Maths::GeoVector3F Position;
            Maths::GeoVector2F UV;
        };

        struct PendingStagingBuffer
        {
            uint64_t UploadIndex;
            std::shared_ptr<NovelRT::Graphics::GraphicsBuffer<TGraphicsBackend>> StagingBuffer;
            std::shared_ptr<
                NovelRT::Graphics::GraphicsResourceMemoryRegion<NovelRT::Graphics::GraphicsBuffer, TGraphicsBackend>>
                StagingBufferRegion;
            std::shared_ptr<NovelRT::Graphics::GraphicsContext<TGraphicsBackend>> UploadContext;
            std::shared_ptr<NovelRT::Graphics::GraphicsCmdList<TGraphicsBackend>> UploadCmdList;
        };

        struct CameraData
        {
            NovelRT::Ecs::EntityHandle EntityHandle{};
            Components::Camera Camera;
            Components::Viewport Viewport;
            NovelRT::Ecs::Components::TransformComponent Transform;
            NovelRT::Utilities::ObjectPoolRef<BufferRegionInnerType> BufferRegion;
        };

        struct PendingGraphicsContext
        {
            uint64_t FrameIndex;
            std::shared_ptr<NovelRT::Graphics::GraphicsContext<TGraphicsBackend>> Context;
            std::vector<CameraData> Cameras;
        };

        struct TextureCacheItem
        {
            TextureRegionPtr TextureRegion;
            Maths::GeoVector2F TextureSize;
        };

        struct TextureCache
        {
            NovelRT::ResourceManagement::TextureMetadata TextureMetadata;
            std::shared_ptr<NovelRT::Graphics::GraphicsTexture<TGraphicsBackend>> TextureRegion;
        };

        std::shared_ptr<ResourceManagement::Desktop::DesktopResourceLoader> _resourceLoader;
        std::shared_ptr<NovelRT::Graphics::GraphicsDevice<TGraphicsBackend>> _graphicsDevice;
        std::shared_ptr<NovelRT::Graphics::GraphicsMemoryAllocator<TGraphicsBackend>> _memoryAllocator;

        std::shared_ptr<NovelRT::Graphics::GraphicsBuffer<TGraphicsBackend>> _vertexBuffer;
        BufferRegionPtr _vertexBufferRegion;
        std::shared_ptr<NovelRT::Graphics::GraphicsPipeline<TGraphicsBackend>> _pipeline;

        SpritePass _renderPass;

        std::shared_ptr<NovelRT::Graphics::GraphicsSurfaceContext<TGraphicsBackend>> _surfaceContext;

        std::unordered_map<uuids::uuid, TextureCacheItem> _textureCache;
        std::unordered_set<uuids::uuid> _pendingLoads;

        std::shared_ptr<NovelRT::Graphics::GraphicsSemaphore<TGraphicsBackend>> _uploadSemaphore;
        uint64_t _submittedUploads{0};
        std::vector<PendingStagingBuffer> _pendingStagingBuffers;

        NovelRT::Utilities::ObjectPool<BufferRegionInnerType> _cameraBufferPool;

        std::vector<PendingGraphicsContext> _pendingContexts;

        uint64_t _frameCounter{0};
        std::shared_ptr<NovelRT::Graphics::GraphicsSemaphore<TGraphicsBackend>> _orchestratorSubmissionSemaphore;
        std::optional<EntityHandle> _orchestratorSubmissionSemaphoreEntity;

        // FIXME: The fact we need this really bugs me but until we have side-car support I'm not sure how else to
        //  safely return the data from the completed out-of-scheduler task that we spin up. - Matt J.
        std::unique_ptr<tbb::mutex> _textureUploadMutex;

        void HandleNewSpriteTextures(Catalogue catalogue)
        {
            auto lastCompletedUpload = _uploadSemaphore->GetValue();

            _pendingStagingBuffers.erase(std::remove_if(_pendingStagingBuffers.begin(), _pendingStagingBuffers.end(),
                                                        [lastCompletedUpload](const auto& pending)
                                                        { return pending.UploadIndex <= lastCompletedUpload; }),
                                         _pendingStagingBuffers.end());

            auto [spriteView, loadRequestsView] =
                catalogue.GetComponentViews<Components::Sprite, Components::SpriteLoadRequest>();

            std::vector<uuids::uuid> assetIds = {};

            const auto lastCompleted = _uploadSemaphore->GetValue();
            for (auto [entityId, loadRequest] : loadRequestsView)
            {
                bool isLoadedAlready = _textureCache.find(loadRequest.AssetId) != _textureCache.end();

                if (isLoadedAlready || (loadRequest.HasBeenLoadedFromDisk && loadRequest.UploadIndex < lastCompleted))
                {
                    loadRequestsView.RemoveComponent(entityId);
                    continue;
                }

                if (_pendingLoads.contains(loadRequest.AssetId))
                {
                    continue;
                }

                _pendingLoads.insert(loadRequest.AssetId);

                assetIds.push_back(loadRequest.AssetId);
            }

            for (auto [entityId, sprite] : spriteView)
            {
                if (_textureCache.find(sprite.assetId) != _textureCache.end() || _pendingLoads.contains(sprite.assetId))
                {
                    continue;
                }

                _pendingLoads.insert(sprite.assetId);

                assetIds.push_back(sprite.assetId);
            }

            if (assetIds.size() != 0)
            {
                catalogue.ScheduleWithCompletion(
                    [this, assetIds]()
                    {
                        std::vector<ResourceManagement::TextureMetadata> result(assetIds.size());
                        std::transform(assetIds.begin(), assetIds.end(), result.begin(),
                                       [this](auto& assetId) { return _resourceLoader->LoadTexture(assetId); });
                        return result;
                    },
                    [this](Timing::Timestamp /* now */, Timing::Timestamp::duration /*delta*/,
                           Catalogue completionCatalogue,
                           std::vector<ResourceManagement::TextureMetadata> textureMetadata)
                    {
                        std::vector<TextureCache> newTextures;
                        size_t totalSize = 0;
                        std::vector<std::shared_ptr<NovelRT::Graphics::GraphicsTexture<TGraphicsBackend>>>
                            texture2DVector = {};
                        for (auto texture : textureMetadata)
                        {
                            auto texture2D =
                                _memoryAllocator->CreateTexture2DClampToEdgeGpuWriteOnly(texture.width, texture.height);

                            totalSize += texture2D->GetSize();

                            TextureCache textureCache =
                                TextureCache{.TextureMetadata = texture, .TextureRegion = texture2D};
                            newTextures.push_back(textureCache);
                        }

                        NovelRT::Graphics::GraphicsBufferCreateInfo bufferCreateInfo{
                            .cpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Write,
                            .gpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Read,
                            .size = totalSize};

                        auto textureStagingBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);

                        // this was getting unreadable. - Matt J.
                        using Access = NovelRT::Graphics::GraphicsMemoryAccessMode;
                        using Stage = NovelRT::Graphics::GraphicsPipelineVisibility;
                        using Layout = NovelRT::Graphics::ImageLayout;

                        auto gfxContext = _graphicsDevice->CreateTransferContext();
                        auto uploadCmdList = gfxContext->CreateCmdList();

                        std::vector<BufferRegionPtr> stagingBufferRegions{};
                        stagingBufferRegions.reserve(newTextures.size());

                        uploadCmdList->Begin();

                        std::lock_guard guard(*_textureUploadMutex);

                        auto [semaphoresView, loadRequestsView] =
                            completionCatalogue.GetComponentViews<Components::TrackedSemaphore<TGraphicsBackend>,
                                                                  Components::SpriteLoadRequest>();

                        const auto uploadIndex = ++_submittedUploads;

                        Components::TrackedSemaphore<TGraphicsBackend> newUploadTracker{
                            .semaphore = new std::shared_ptr<NovelRT::Graphics::GraphicsSemaphore<TGraphicsBackend>>(
                                _uploadSemaphore),
                            .signalValue = uploadIndex};

                        for (auto [texture, texture2D] : newTextures)
                        {

                            auto texture2DRegion = texture2D->Allocate(texture2D->GetSize(), 4);
                            auto textureStagingBufferRegion = textureStagingBuffer->Allocate(texture2D->GetSize(), 4);

                            auto pTextureData = textureStagingBuffer->template Map<uint8_t>(textureStagingBufferRegion);

                            NovelRT::Utilities::Memory::Copy(std::span<const uint8_t>(texture.data), pTextureData);

                            textureStagingBuffer->UnmapAndWrite(textureStagingBufferRegion);

                            uploadCmdList->CmdTransitionTextureTo(texture2D, Layout::Undefined, Layout::DstTransfer,
                                                                  Access::None, Access::TransferWrite, Stage::TopOfPipe,
                                                                  Stage::Transfer);
                            uploadCmdList->CmdCopy(texture2D, textureStagingBufferRegion);
                            uploadCmdList->CmdTransitionTextureTo(texture2D, Layout::DstTransfer,
                                                                  Layout::ShaderReadOnlyOptimal, Access::TransferWrite,
                                                                  Access::None, Stage::Transfer, Stage::BottomOfPipe);

                            stagingBufferRegions.push_back(textureStagingBufferRegion);
                            _textureCache.emplace(
                                texture.databaseHandle,
                                TextureCacheItem{texture2DRegion,
                                                 Maths::GeoVector2F(static_cast<float>(texture.width),
                                                                    static_cast<float>(texture.height))});

                            _pendingLoads.erase(texture.databaseHandle);

                            for (auto [loadRequestEntity, loadRequestComp] : loadRequestsView)
                            {
                                if (loadRequestComp.AssetId == texture.databaseHandle)
                                {
                                    auto compCopy = loadRequestComp;
                                    compCopy.HasBeenLoadedFromDisk = true;
                                    compCopy.UploadIndex = uploadIndex;
                                    loadRequestsView.PushComponentAssignmentInstruction(loadRequestEntity, compCopy);
                                    continue;
                                }
                            }
                        }

                        uploadCmdList->End();

                        std::vector<std::shared_ptr<NovelRT::Graphics::GraphicsCmdList<TGraphicsBackend>>> list{
                            uploadCmdList};

                        _pendingStagingBuffers.reserve(_pendingStagingBuffers.size() + stagingBufferRegions.size());
                        std::vector<std::pair<std::shared_ptr<NovelRT::Graphics::GraphicsSemaphore<TGraphicsBackend>>,
                                              uint64_t>>
                            signalSemaphores{std::make_pair(_uploadSemaphore, uploadIndex)};
                        _graphicsDevice->QueueSubmit(list, signalSemaphores);

                        for (const auto& region : stagingBufferRegions)
                        {
                            _pendingStagingBuffers.push_back(
                                {uploadIndex, textureStagingBuffer, region, gfxContext, uploadCmdList});
                        }

                        auto id = completionCatalogue.CreateEntity();

                        semaphoresView.AddComponent(id, newUploadTracker);
                    });
            }
        }

        [[nodiscard]] Maths::GeoMatrix4x4F GetGlobalTransform(Catalogue& catalogue,
                                                              EntityHandle spriteEntity,
                                                              std::map<EntityHandle, Maths::GeoMatrix4x4F>& cache,
                                                              float aspectRatio)
        {
            if (cache.contains(spriteEntity))
            {
                return cache[spriteEntity];
            }

            auto [transformView, graphView] =
                catalogue
                    .GetComponentViews<Ecs::Components::TransformComponent, Ecs::Components::EntityGraphComponent>();

            auto graphComponent = graphView.GetComponent(spriteEntity);
            auto transform = Maths::GeoMatrix4x4F::GetDefaultIdentity();

            if (graphComponent.parent != std::numeric_limits<EntityHandle>::max())
            {
                transform = GetGlobalTransform(catalogue, graphComponent.parent, cache, aspectRatio);
            }

            auto transformComponent = transformView.GetComponent(spriteEntity);

            transform.Translate(Ecs::Components::TransformComponent::TransformToVector3F(transformComponent, 0.0f));

            // This code is for handling the aspect ratio;
            // we have to scale it based on aspect first, THEN rotate it
            // then scale it back. - Matt J.
            transform.Scale(Maths::GeoVector2F(1.0f / aspectRatio, 1.0f));
            transform.Rotate(transformComponent.rotationInRadians);
            transform.Scale(Maths::GeoVector2F(aspectRatio, 1.0f));

            // Apply the real scale again.
            transform.Scale(transformComponent.scale);

            cache[spriteEntity] = transform;
            return transform;
        }

        void SubmitToOrchestrator(Catalogue& catalogue)
        {
            auto lastSubmittedFrame = _orchestratorSubmissionSemaphore->GetValue();

            _pendingContexts.erase(std::remove_if(_pendingContexts.begin(), _pendingContexts.end(),
                                                  [lastSubmittedFrame](const auto& pending)
                                                  { return pending.FrameIndex < lastSubmittedFrame; }),
                                   _pendingContexts.end());

            auto [renderPassView, cmdListView, spriteView, transformView, trackedSemaphoresView, cameraView,
                  viewportView, graphView] =
                catalogue.GetComponentViews<Components::RenderPass<TGraphicsBackend>,
                                            Components::BuiltCommandList<TGraphicsBackend>, Components::Sprite,
                                            Ecs::Components::TransformComponent,
                                            Components::TrackedSemaphore<TGraphicsBackend>, Components::Camera,
                                            Components::Viewport, NovelRT::Ecs::Components::EntityGraphComponent>();

            const Maths::GeoVector2F surfaceSize = _surfaceContext->GetSurface()->GetSize();

            if (surfaceSize.x <= 0.0f || surfaceSize.y <= 0.0f)
            {
                return;
            }

            std::vector<CameraData> worldSpaceCameras{};

            for (auto [cameraEntityHandle, camera] : cameraView)
            {
                if (camera.isScreenSpace || camera.referenceResolutionWidth <= 0 ||
                    camera.referenceResolutionHeight <= 0)
                {
                    continue;
                }

                Components::Viewport viewport = viewportView.GetComponent(cameraEntityHandle);

                // This is an implementation detail - we convert the relative viewport position and size into pixels
                // based on the current surface size. This keeps each viewport in its intended region as the surface
                // resizes, without changing the stored component or the camera's projection.
                viewport.x *= surfaceSize.x;
                viewport.y *= surfaceSize.y;
                viewport.width *= surfaceSize.x;
                viewport.height *= surfaceSize.y;

                if (viewport.width <= 0.0f || viewport.height <= 0.0f)
                {
                    continue;
                }

                NovelRT::Ecs::Components::TransformComponent cameraTransform =
                    transformView.GetComponent(cameraEntityHandle);

                worldSpaceCameras.push_back(
                    {cameraEntityHandle, camera, viewport, cameraTransform, _cameraBufferPool.Get()});
            }

            if (worldSpaceCameras.empty())
            {
                return; // Not the sprite renderer's job to manage the window or surface
            }

            auto context = _graphicsDevice->CreateGraphicsContext();

            if (!_orchestratorSubmissionSemaphoreEntity.has_value())
            {
                _orchestratorSubmissionSemaphoreEntity = catalogue.CreateEntity();
            }

            Components::TrackedSemaphore<TGraphicsBackend> signalSemaComponent{};
            signalSemaComponent.isWaitSemaphore = false;
            signalSemaComponent.semaphore = new std::shared_ptr<NovelRT::Graphics::GraphicsSemaphore<TGraphicsBackend>>(
                _orchestratorSubmissionSemaphore);
            signalSemaComponent.signalValue = ++_frameCounter;

            trackedSemaphoresView.AddComponent(_orchestratorSubmissionSemaphoreEntity.value(), signalSemaComponent);

            std::vector<std::map<EntityHandle, Maths::GeoMatrix4x4F>> transformCaches(worldSpaceCameras.size());

            for (auto [entityId, sprite] : spriteView)
            {
                auto textureCacheIterator = _textureCache.find(sprite.assetId);

                if (textureCacheIterator == _textureCache.end())
                {
                    continue;
                }

                auto& texture = (*textureCacheIterator).second;

                auto currentCmdList =
                    context->CreateCmdList(std::optional<NovelRT::Graphics::SecondaryCmdListInfo<TGraphicsBackend>>(
                        {_renderPass.RenderPass, 0}));

                currentCmdList->Begin();
                currentCmdList->CmdBindPipeline(_pipeline);

                std::array<
                    std::reference_wrapper<const std::shared_ptr<NovelRT::Graphics::GraphicsBuffer<TGraphicsBackend>>>,
                    1>
                    buffers{std::cref(_vertexBuffer)};
                std::array<size_t, 1> offsets{_vertexBufferRegion->GetOffset()};
                currentCmdList->CmdBindVertexBuffers(0, 1, buffers, offsets);

                auto* descriptorSetArray = new std::shared_ptr<
                    NovelRT::Graphics::GraphicsDescriptorSet<TGraphicsBackend>>[worldSpaceCameras.size()];
                size_t descriptorSetIndex = 0;

                for (size_t camIndex = 0; camIndex < worldSpaceCameras.size(); camIndex++)
                {
                    auto& cameraData = worldSpaceCameras[camIndex];

                    const float aspectRatio = static_cast<float>(cameraData.Camera.referenceResolutionWidth) /
                                              static_cast<float>(cameraData.Camera.referenceResolutionHeight);

                    auto model = GetGlobalTransform(catalogue, entityId, transformCaches[camIndex], aspectRatio);

                    auto finalScale = Maths::GeoVector2F(
                        (texture.TextureSize.x / static_cast<float>(cameraData.Camera.referenceResolutionWidth)),
                        (texture.TextureSize.y / static_cast<float>(cameraData.Camera.referenceResolutionHeight)));

                    model.Scale(finalScale);

                    SpritePushConstant pushConstant{
                        .Model = model,
                        .TintColour = Maths::GeoVector4F(sprite.tint.getRScalar(), sprite.tint.getGScalar(),
                                                         sprite.tint.getBScalar(), sprite.tint.getAScalar())};

                    currentCmdList->CmdPushConstants(
                        _pipeline->GetSignature(), NovelRT::Graphics::ShaderProgramVisibility::All, 0,
                        NovelRT::Utilities::Span<uint8_t>(reinterpret_cast<uint8_t*>(&pushConstant),
                                                          sizeof(SpritePushConstant)));

                    NovelRT::Graphics::ViewportInfo viewportInfoStruct{.x = cameraData.Viewport.x,
                                                                       .y = cameraData.Viewport.y +
                                                                            cameraData.Viewport.height,
                                                                       .width = cameraData.Viewport.width,
                                                                       .height = -(cameraData.Viewport.height),
                                                                       .minDepth = 0.0f,
                                                                       .maxDepth = 1.0f};

                    currentCmdList->CmdSetViewport(viewportInfoStruct);
                    currentCmdList->CmdSetScissor(
                        Components::Viewport::ViewportLocationToVector2F(cameraData.Viewport),
                        Components::Viewport::ViewportDimensionsToVector2F(cameraData.Viewport));

                    auto view = cameraData.Camera.CreateViewMatrix(cameraData.Transform);

                    auto projection = cameraData.Camera.CreateProjectionMatrix(cameraData.Camera);

                    auto constantBufferRegion = cameraData.BufferRegion.GetObject();
                    auto pCameraData = constantBufferRegion->template Map<CameraConstantBuffer>();
                    pCameraData[0].View = view;
                    pCameraData[0].Projection = projection;
                    constantBufferRegion->UnmapBytesAndWrite();

                    std::vector<std::shared_ptr<NovelRT::Graphics::GraphicsResourceMemoryRegion<
                        NovelRT::Graphics::GraphicsResource, TGraphicsBackend>>>
                        inputRegions{texture.TextureRegion, constantBufferRegion};

                    auto descriptorSet = _pipeline->CreateDescriptorSet();
                    descriptorSet->AddMemoryRegionsToInputs(inputRegions);
                    descriptorSet->UpdateDescriptorSetData();

                    descriptorSetArray[descriptorSetIndex] = descriptorSet;

                    currentCmdList->CmdBindDescriptorSet(descriptorSet);

                    descriptorSetIndex++;

                    currentCmdList->CmdDraw(6, 1, 0, 0);
                }

                currentCmdList->End();

                Components::RenderPass<TGraphicsBackend> passComponent{.renderPassIndex = _renderPass.RenderPassId,
                                                                       .descriptorSets = descriptorSetArray,
                                                                       .descriptorSetCount = worldSpaceCameras.size()};

                Components::BuiltCommandList<TGraphicsBackend> cmdListComp{
                    .commandList =
                        new std::shared_ptr<NovelRT::Graphics::GraphicsCmdList<TGraphicsBackend>>(currentCmdList)};

                renderPassView.AddComponent(entityId, passComponent);
                cmdListView.AddComponent(entityId, cmdListComp);
            }

            _pendingContexts.emplace_back(_frameCounter, context, std::move(worldSpaceCameras));
        }

    public:
        SpriteRendererSystem(
            std::shared_ptr<NovelRT::Graphics::GraphicsDevice<TGraphicsBackend>> device,
            SpritePass renderPass,
            std::shared_ptr<ResourceManagement::Desktop::DesktopResourceLoader> resourceLoader,
            std::shared_ptr<NovelRT::Graphics::GraphicsMemoryAllocator<TGraphicsBackend>> memoryAllocator,
            std::shared_ptr<NovelRT::Graphics::GraphicsSurfaceContext<TGraphicsBackend>> surfaceContext)
            : _resourceLoader(std::move(resourceLoader)),
              _graphicsDevice(std::move(device)),
              _memoryAllocator(std::move(memoryAllocator)),
              _renderPass(std::move(renderPass)),
              _surfaceContext(std::move(surfaceContext)),
              _uploadSemaphore(_graphicsDevice->CreateSemaphore(0)),
              _cameraBufferPool(
                  [this]
                  {
                      NovelRT::Graphics::GraphicsBufferCreateInfo info{
                          .bufferKind = NovelRT::Graphics::GraphicsBufferKind::Constant,
                          .cpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Write,
                          .gpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Read,
                          .size = sizeof(CameraConstantBuffer)};

                      auto buffer = _memoryAllocator->CreateBuffer(info);
                      return buffer->Allocate(sizeof(CameraConstantBuffer), 16);
                  }),
              _orchestratorSubmissionSemaphore(_graphicsDevice->CreateSemaphore(0)),
              _textureUploadMutex(std::make_unique<tbb::mutex>())
        {
            NovelRT::Graphics::GraphicsBufferCreateInfo bufferCreateInfo{
                .cpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Write,
                .gpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Read,
                .size = static_cast<size_t>(64 * 1024)};

            auto stagingBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);

            bufferCreateInfo.bufferKind = NovelRT::Graphics::GraphicsBufferKind::Vertex;
            bufferCreateInfo.cpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::None;
            bufferCreateInfo.gpuAccessKind = NovelRT::Graphics::GraphicsResourceAccess::Write;

            _vertexBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);

            // NOLINTNEXTLINE - this is correct, shut up clang-tidy.
            _vertexBufferRegion = _vertexBuffer->Allocate(sizeof(SpriteVertexShaderInputs) * 6, 16);

            auto stagingRegion = stagingBuffer->Allocate(sizeof(SpriteVertexShaderInputs) * 6, 16);

            auto pVertexBuffer = stagingBuffer->template Map<SpriteVertexShaderInputs>(stagingRegion);

            pVertexBuffer[0] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(-1.f, 1.f, 0.0f), Maths::GeoVector2F(0.0f, 0.0f)};
            pVertexBuffer[1] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(1.f, 1.f, 0.0f), Maths::GeoVector2F(1.0f, 0.0f)};
            pVertexBuffer[2] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(-1.f, -1.f, 0.0f), Maths::GeoVector2F(0.0f, 1.0f)};
            pVertexBuffer[3] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(-1.f, -1.f, 0.0f), Maths::GeoVector2F(0.0f, 1.0f)};
            pVertexBuffer[4] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(1.f, 1.f, 0.0f), Maths::GeoVector2F(1.0f, 0.0f)};
            pVertexBuffer[5] =
                SpriteVertexShaderInputs{Maths::GeoVector3F(1.f, -1.f, 0.0f), Maths::GeoVector2F(1.0f, 1.0f)};

            stagingBuffer->UnmapAndWrite(stagingRegion);

            auto vertShaderData = _resourceLoader->LoadShaderSource("SpriteVertex.spv");
            auto pixelShaderData = _resourceLoader->LoadShaderSource("SpritePixel.spv");

            std::vector<NovelRT::Graphics::GraphicsPipelineInputElement> elements{
                NovelRT::Graphics::GraphicsPipelineInputElement(
                    typeid(Maths::GeoVector3F), NovelRT::Graphics::GraphicsPipelineInputElementKind::Position, 12),
                NovelRT::Graphics::GraphicsPipelineInputElement(
                    typeid(Maths::GeoVector2F), NovelRT::Graphics::GraphicsPipelineInputElementKind::TextureCoordinate,
                    8)};

            std::vector<NovelRT::Graphics::GraphicsPipelineInput> inputs{
                NovelRT::Graphics::GraphicsPipelineInput(elements)};

            std::vector<NovelRT::Graphics::GraphicsPipelineResource> resources{
                NovelRT::Graphics::GraphicsPipelineResource(NovelRT::Graphics::GraphicsPipelineResourceKind::Texture,
                                                            NovelRT::Graphics::ShaderProgramVisibility::Pixel),
                NovelRT::Graphics::GraphicsPipelineResource(
                    NovelRT::Graphics::GraphicsPipelineResourceKind::ConstantBuffer,
                    NovelRT::Graphics::ShaderProgramVisibility::Vertex)};

            std::vector<NovelRT::Graphics::GraphicsPushConstantRange> pushConstantRanges{
                NovelRT::Graphics::GraphicsPushConstantRange{.visibilityFlags =
                                                                 NovelRT::Graphics::ShaderProgramVisibility::All,
                                                             .offset = 0,
                                                             .size = sizeof(SpritePushConstant)}};

            auto signature = _graphicsDevice->CreatePipelineSignature(
                NovelRT::Graphics::GraphicsPipelineBlendFactor::SrcAlpha,
                NovelRT::Graphics::GraphicsPipelineBlendFactor::OneMinusSrcAlpha, inputs, resources,
                NovelRT::Utilities::Span<NovelRT::Graphics::GraphicsPushConstantRange>(pushConstantRanges));

            auto vertShaderProg = _graphicsDevice->CreateShaderProgram(
                "main", NovelRT::Graphics::ShaderProgramKind::Vertex, vertShaderData.shaderCode);
            auto pixelShaderProg = _graphicsDevice->CreateShaderProgram(
                "main", NovelRT::Graphics::ShaderProgramKind::Pixel, pixelShaderData.shaderCode);

            _pipeline =
                _graphicsDevice->CreatePipeline(signature, vertShaderProg, pixelShaderProg, _renderPass.RenderPass);

            auto gfxContext = _graphicsDevice->CreateTransferContext();
            auto cmdList = gfxContext->CreateCmdList();
            cmdList->Begin();
            cmdList->CmdCopy(_vertexBufferRegion, stagingRegion);
            cmdList->End();

            std::vector<std::shared_ptr<NovelRT::Graphics::GraphicsCmdList<TGraphicsBackend>>> lists{cmdList};

            _graphicsDevice->QueueSubmit(lists);
            _graphicsDevice->WaitForIdle();
        }

        void Update(Timing::Timestamp /* now */, Timing::Timestamp::duration /* delta */, Catalogue catalogue) final
        {
            HandleNewSpriteTextures(catalogue);
            SubmitToOrchestrator(catalogue);
        }
    };
}
