#pragma once
// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <NovelRT/Exceptions/FileNotFoundException.hpp>
#include <NovelRT/Graphics/GraphicsBuffer.hpp>
#include <NovelRT/Graphics/GraphicsCmdList.hpp>
#include <NovelRT/Graphics/GraphicsMemoryAccessMode.hpp>
#include <NovelRT/Graphics/GraphicsMemoryAllocator.hpp>
#include <NovelRT/Graphics/GraphicsPipelineInput.hpp>
#include <NovelRT/Graphics/GraphicsPipelineInputElement.hpp>
#include <NovelRT/Graphics/GraphicsPipelineResource.hpp>
#include <NovelRT/Graphics/GraphicsPipelineResourceKind.hpp>
#include <NovelRT/Graphics/GraphicsPipelineVisibility.hpp>
#include <NovelRT/Graphics/GraphicsTexture.hpp>
#include <NovelRT/Graphics/ShaderProgramVisibility.hpp>
#include <NovelRT/Input/InputProvider.hpp>
#include <NovelRT/Logging/BuiltInLogSections.hpp>
#include <NovelRT/Logging/LoggingService.hpp>
#include <NovelRT/ResourceManagement/ResourceLoader.hpp>
#include <NovelRT/Utilities/Macros.hpp>
#include <NovelRT/Utilities/Memory.hpp>
#include <NovelRT/Utilities/Paths.hpp>
#include <NovelRT/Utilities/Span.hpp>
#include <NovelRT/Windowing/WindowProvider.hpp>

#include <array>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <unordered_map>
#include <vector>

#include <imgui.h>

using namespace NovelRT::Graphics;
using namespace NovelRT::Input;
using namespace NovelRT::ResourceManagement;

namespace NovelRT::UI::ImGui
{
    template<typename TGraphicsBackend, typename TInputBackend, typename TWindowingBackend>
    class ImGuiUIProvider final
        : public std::enable_shared_from_this<ImGuiUIProvider<TGraphicsBackend, TInputBackend, TWindowingBackend>>
    {
    private:
        inline void LoadFontFile(const std::string& name,
                                 std::filesystem::path relativeFontTarget,
                                 int32_t pixelSize,
                                 float rasterizerDensity)
        {
            auto metadata = _resourceLoader->LoadFont(relativeFontTarget);

            ImFontConfig config{};
            config.FontDataOwnedByAtlas = false;
            config.FontData = metadata.fontData.data();
            config.FontDataSize = static_cast<int>(metadata.fontDataSize);
            config.SizePixels = static_cast<float>(pixelSize);
            config.RasterizerDensity = rasterizerDensity;
            name.copy(config.Name, std::string::npos, 0);

            ImGuiIO& io = ::ImGui::GetIO();
            ImFont* font = io.Fonts->AddFont(&config);
            _fontCache.emplace(std::make_pair(name, font));
        }

        struct CachedBufferObject
        {
            std::shared_ptr<Graphics::GraphicsBuffer<TGraphicsBackend>> buffer;
            uint32_t frameLifetime;
        };

        struct CachedCmdListObject
        {
            std::shared_ptr<Graphics::GraphicsCmdList<TGraphicsBackend>> buffer;
            uint32_t frameLifetime;
        };

        struct CachedDescriptorSetObject
        {
            std::shared_ptr<Graphics::GraphicsDescriptorSet<TGraphicsBackend>> descriptorSet;
            uint32_t frameLifetime;
        };

        struct TexInfo
        {
            std::shared_ptr<GraphicsTexture<TGraphicsBackend>> texture;
            std::shared_ptr<GraphicsResourceMemoryRegion<GraphicsTexture, TGraphicsBackend>> region;
        };

        std::shared_ptr<Windowing::WindowProvider<TWindowingBackend>> _windowProvider;
        std::shared_ptr<Input::InputProvider<TInputBackend>> _inputProvider;
        std::shared_ptr<Graphics::GraphicsDevice<TGraphicsBackend>> _graphicsDevice;
        std::shared_ptr<Graphics::GraphicsMemoryAllocator<TGraphicsBackend>> _memoryAllocator;
        std::shared_ptr<ResourceManagement::ResourceLoader> _resourceLoader;
        bool _showMetricsWindow;

        std::map<std::string, ImFont*> _fontCache;
        std::unordered_map<ImTextureID, TexInfo> _textureMap;
        std::vector<CachedBufferObject> _bufferCache;
        std::vector<CachedCmdListObject> _cmdListCache;
        std::vector<CachedDescriptorSetObject> _descriptorSetCache;

        std::shared_ptr<ImGuiContext> _imguiContext;
        NovelRT::Logging::LoggingService _logger;

        bool _drawEnabled = false;
        ImDrawData* _cachedDrawData = nullptr;
        int32_t _defaultFontPixelSize = 20;
        uint32_t _defaultFramePersistenceCount = 5u;

        NovelRT::Input::InputAction _mouseInputAction;
        NovelRT::Maths::GeoVector2F _initialWindowSize;

        std::shared_ptr<GraphicsPipeline<TGraphicsBackend>> _pipeline;
        std::shared_ptr<GraphicsPipelineSignature<TGraphicsBackend>> _pipelineSignature;
        std::shared_ptr<GraphicsRenderPass<TGraphicsBackend>> _renderpass;
        std::shared_ptr<GraphicsBuffer<TGraphicsBackend>> _currentVertexBuffer;
        std::shared_ptr<GraphicsResourceMemoryRegion<GraphicsBuffer, TGraphicsBackend>> _currentVertexBufferRegion;
        std::shared_ptr<GraphicsResourceMemoryRegion<GraphicsBuffer, TGraphicsBackend>> _currentIndexBufferRegion;

        inline void CreateDedicatedRenderPass()
        {
            // Create Render Pass
            if (_renderpass == nullptr)
            {
                NovelRT::Graphics::GraphicsRenderPassDescription passDesc{};
                NovelRT::Graphics::GraphicsAttachmentDescription attachmentDesc{};

                attachmentDesc.texelFormat = _graphicsDevice->GetSwapchain()->GetFormat();

                attachmentDesc.loadOp = NovelRT::Graphics::LoadOp::Load;
                attachmentDesc.storeOp = NovelRT::Graphics::StoreOp::Store;
                attachmentDesc.initialLayout = NovelRT::Graphics::ImageLayout::Present;
                attachmentDesc.finalLayout = NovelRT::Graphics::ImageLayout::Present;

                passDesc.attachmentDescriptions.push_back(attachmentDesc);
                _renderpass = _graphicsDevice->CreateRenderPass(passDesc);
            }

            // Load shader files for ImGui
            auto vertImguiShader = _resourceLoader->LoadShaderSource("imgui_vert.spv");
            auto pixelImguiShader = _resourceLoader->LoadShaderSource("imgui_frag.spv");

            // Define elements that make up vertex shader
            std::vector<GraphicsPipelineInputElement> elements{
                GraphicsPipelineInputElement(typeid(NovelRT::Maths::GeoVector2F),
                                             GraphicsPipelineInputElementKind::Position, 8),
                GraphicsPipelineInputElement(typeid(NovelRT::Maths::GeoVector2F),
                                             GraphicsPipelineInputElementKind::Normal, 8),
                GraphicsPipelineInputElement(typeid(ImU32), GraphicsPipelineInputElementKind::Colour, sizeof(ImU32))};

            // Because we use push constants, define them here
            std::vector<GraphicsPushConstantRange> pushConstants{
                GraphicsPushConstantRange{ShaderProgramVisibility::Vertex, 0, sizeof(float) * 4}};

            std::vector<GraphicsPipelineInput> inputs{GraphicsPipelineInput(elements)};
            std::vector<GraphicsPipelineResource> resources{
                GraphicsPipelineResource(GraphicsPipelineResourceKind::Texture, ShaderProgramVisibility::Pixel)};
            // Create pipeline signature
            _pipelineSignature = _graphicsDevice->CreatePipelineSignature(GraphicsPipelineBlendFactor::SrcAlpha,
                                                                          GraphicsPipelineBlendFactor::OneMinusSrcAlpha,
                                                                          inputs, resources, pushConstants);
            auto imVertProg =
                _graphicsDevice->CreateShaderProgram("main", ShaderProgramKind::Vertex, vertImguiShader.shaderCode);
            auto imPixProg =
                _graphicsDevice->CreateShaderProgram("main", ShaderProgramKind::Pixel, pixelImguiShader.shaderCode);

            // Create pipeline
            _pipeline = _graphicsDevice->CreatePipeline(_pipelineSignature, imVertProg, imPixProg, _renderpass, true);
        }

    public:
        ImGuiUIProvider(std::shared_ptr<Windowing::WindowProvider<TWindowingBackend>> windowProvider,
                        std::shared_ptr<Input::InputProvider<TInputBackend>> inputProvider,
                        std::shared_ptr<Graphics::GraphicsDevice<TGraphicsBackend>> graphicsDevice,
                        std::shared_ptr<Graphics::GraphicsMemoryAllocator<TGraphicsBackend>> memoryAllocator,
                        std::shared_ptr<ResourceManagement::ResourceLoader> resourceLoader,
                        std::shared_ptr<Graphics::GraphicsRenderPass<TGraphicsBackend>> renderPass,
                        bool debugMode = false)
            : _windowProvider(std::move(windowProvider)),
              _inputProvider(std::move(inputProvider)),
              _graphicsDevice(std::move(graphicsDevice)),
              _memoryAllocator(std::move(memoryAllocator)),
              _resourceLoader(std::move(resourceLoader)),
              _showMetricsWindow(debugMode),

              _fontCache(),
              _bufferCache(),
              _cmdListCache(),
              _descriptorSetCache(),

              _imguiContext(nullptr),
              _logger(NovelRT::Logging::CONSOLE_LOG_GFX)
        {
            ::IMGUI_CHECKVERSION();
            _imguiContext = std::shared_ptr<ImGuiContext>{::ImGui::CreateContext(), ::ImGui::DestroyContext};
            auto& io = ::ImGui::GetIO();
            ::ImGui::StyleColorsDark();

            io.IniFilename = NULL;
            io.BackendPlatformName = "NovelRT";
            io.BackendFlags |= ImGuiBackendFlags_HasMouseCursors;
            io.BackendFlags |= ImGuiBackendFlags_HasSetMousePos;
            io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset;
            io.ClipboardUserData = &_windowProvider;
            io.GetClipboardTextFn = [](void* userData) -> const char*
            {
                auto provider =
                    *reinterpret_cast<std::shared_ptr<Windowing::WindowProvider<TWindowingBackend>>*>(userData);
                return provider->GetClipboardText();
            };
            io.SetClipboardTextFn = [](void* userData, const char* text)
            {
                auto provider =
                    *reinterpret_cast<std::shared_ptr<Windowing::WindowProvider<TWindowingBackend>>*>(userData);
                provider->SetClipboardText(std::string(text));
            };
            io.BackendRendererName = "NovelRT";

            ::ImGui::GetMainViewport()->PlatformHandleRaw = (void*)_windowProvider->GetHandle();
            _initialWindowSize = _windowProvider->GetWindowSize();
            io.DisplaySize = ImVec2(_initialWindowSize.x, _initialWindowSize.y);

            NovelRT::Maths::GeoVector2F scale = _windowProvider->GetFramebufferScale();
            io.DisplayFramebufferScale = ImVec2(scale.x, scale.y);

            if (renderPass != nullptr)
            {
                _renderpass = std::move(renderPass);
            }
            else
            {
                CreateDedicatedRenderPass();
            }
        }

        ImGuiUIProvider(std::shared_ptr<Windowing::WindowProvider<TWindowingBackend>> windowProvider,
                        std::shared_ptr<Input::InputProvider<TInputBackend>> inputProvider,
                        std::shared_ptr<Graphics::GraphicsDevice<TGraphicsBackend>> graphicsDevice,
                        std::shared_ptr<Graphics::GraphicsMemoryAllocator<TGraphicsBackend>> memoryAllocator,
                        std::shared_ptr<ResourceManagement::ResourceLoader> resourceLoader,
                        bool debugMode = false)
            : ImGuiUIProvider(windowProvider,
                              inputProvider,
                              graphicsDevice,
                              memoryAllocator,
                              resourceLoader,
                              nullptr,
                              debugMode)
        {
        }

        ~ImGuiUIProvider() = default;

        void AddFontToUpload(const std::string& name, const std::string& filePath)
        {
            Maths::GeoVector2F scale = _windowProvider->GetFramebufferScale();
            float density = (scale.x + scale.y) * 0.5f;
            if (density <= 0.0f)
            {
                density = 1.0f;
            }
            LoadFontFile(name, filePath, _defaultFontPixelSize, density);
        }

        void BeginFrame(float deltaTime)
        {
            auto& io = ::ImGui::GetIO();
            auto windowSize = _windowProvider->GetWindowSize();
            auto windowScale = _windowProvider->GetFramebufferScale();
            io.DisplaySize = ImVec2(windowSize.x, windowSize.y);
            io.DisplayFramebufferScale = ImVec2(windowScale.x, windowScale.y);
            io.DeltaTime = deltaTime;

            float scaleX = windowSize.x / _initialWindowSize.x;
            float scaleY = windowSize.y / _initialWindowSize.y;

            io.FontGlobalScale = (scaleX + scaleY) * 0.5f;

            auto mousePos = _inputProvider->GetRawMousePosition();
            io.AddMousePosEvent(mousePos.x, mousePos.y);
            auto state = _inputProvider->GetKeyState(_mouseInputAction.actionName);
            if (state == KeyState::KeyDown || state == KeyState::KeyDownHeld)
            {
                io.AddMouseButtonEvent(0, true);
            }
            else
            {
                io.AddMouseButtonEvent(0, false);
            }

            ::ImGui::NewFrame();
            if (_showMetricsWindow)
            {
                ::ImGui::ShowMetricsWindow(&_showMetricsWindow);
            }
        }

        void EndFrame()
        {
            ::ImGui::Render();

            for (auto it = _bufferCache.begin(); it != _bufferCache.end();)
            {
                it->frameLifetime--;
                if (it->frameLifetime <= 0)
                {
                    it = _bufferCache.erase(it);
                }
                else
                {
                    it++;
                }
            }

            for (auto it = _cmdListCache.begin(); it != _cmdListCache.end();)
            {
                it->frameLifetime--;
                if (it->frameLifetime <= 0)
                {
                    it = _cmdListCache.erase(it);
                }
                else
                {
                    it++;
                }
            }

            for (auto it = _descriptorSetCache.begin(); it != _descriptorSetCache.end();)
            {
                it->frameLifetime--;
                if (it->frameLifetime <= 0)
                {
                    it = _descriptorSetCache.erase(it);
                }
                else
                {
                    it++;
                }
            }
        }

        bool UploadToGPU(std::shared_ptr<Graphics::GraphicsCmdList<TGraphicsBackend>> currentCmdList)
        {
            ImDrawData* drawData = ::ImGui::GetDrawData();

            if (drawData == nullptr || drawData->TotalVtxCount <= 0)
            {
                _drawEnabled = false;
                return false;
            }
            _drawEnabled = true;
            currentCmdList->Begin();

            size_t vertexSize = static_cast<size_t>(drawData->TotalVtxCount) * sizeof(ImDrawVert);
            size_t indexSize = static_cast<size_t>(drawData->TotalIdxCount) * sizeof(ImDrawIdx);

            // Create buffers
            GraphicsBufferCreateInfo bufferCreateInfo{};
            bufferCreateInfo.cpuAccessKind = GraphicsResourceAccess::Write;
            bufferCreateInfo.gpuAccessKind = GraphicsResourceAccess::Read;
            bufferCreateInfo.size = vertexSize;
            auto vertexStagingBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);
            _bufferCache.emplace_back(CachedBufferObject{vertexStagingBuffer, _defaultFramePersistenceCount});

            bufferCreateInfo.bufferKind = GraphicsBufferKind::Vertex;
            bufferCreateInfo.cpuAccessKind = GraphicsResourceAccess::None;
            bufferCreateInfo.gpuAccessKind = GraphicsResourceAccess::Write;
            auto vertexBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);
            _bufferCache.emplace_back(CachedBufferObject{vertexBuffer, _defaultFramePersistenceCount});

            // Create index buffer + staging
            bufferCreateInfo.bufferKind = GraphicsBufferKind::Default;
            bufferCreateInfo.cpuAccessKind = GraphicsResourceAccess::Write;
            bufferCreateInfo.gpuAccessKind = GraphicsResourceAccess::Read;
            bufferCreateInfo.size = indexSize;
            auto indexStagingBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);
            _bufferCache.emplace_back(CachedBufferObject{indexStagingBuffer, _defaultFramePersistenceCount});

            bufferCreateInfo.bufferKind = GraphicsBufferKind::Index;
            bufferCreateInfo.cpuAccessKind = GraphicsResourceAccess::None;
            bufferCreateInfo.gpuAccessKind = GraphicsResourceAccess::Write;
            auto indexBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);
            _bufferCache.emplace_back(CachedBufferObject{indexBuffer, _defaultFramePersistenceCount});

            // Allocate buffers
            auto vertexBufferRegion = vertexBuffer->Allocate(vertexSize, 4);
            auto vertexStageBufferRegion = vertexStagingBuffer->Allocate(vertexSize, 4);
            auto indexBufferRegion = indexBuffer->Allocate(indexSize, 4);
            auto indexStageBufferRegion = indexStagingBuffer->Allocate(indexSize, 4);

            // Map vertex buffer to region
            auto pVertexBuffer = vertexStagingBuffer->template Map<ImDrawVert>(vertexBufferRegion);
            auto pVertPtr = pVertexBuffer.data();
            // Map index buffer to region
            auto pIndexbuffer = indexStagingBuffer->template Map<ImDrawIdx>(indexBufferRegion);
            auto pIdxPtr = pIndexbuffer.data();

            // Slamjam the vertex buffer and index buffer data into their regions
            for (int i = 0; i < drawData->CmdListsCount; i++)
            {
                ImDrawList* list = drawData->CmdLists[i];

                // Copy vertex and index data
                memcpy(pVertPtr, list->VtxBuffer.Data, static_cast<size_t>(list->VtxBuffer.Size) * sizeof(ImDrawVert));
                memcpy(pIdxPtr, list->IdxBuffer.Data, static_cast<size_t>(list->IdxBuffer.Size) * sizeof(ImDrawIdx));

                pVertPtr += list->VtxBuffer.Size;
                pIdxPtr += list->IdxBuffer.Size;
            }

            // Unmap and copy to GPU
            vertexStagingBuffer->UnmapAndWrite(vertexBufferRegion);
            indexStagingBuffer->UnmapAndWrite(indexBufferRegion);
            currentCmdList->CmdCopy(vertexBufferRegion, vertexStageBufferRegion);
            currentCmdList->CmdCopy(indexBufferRegion, indexStageBufferRegion);

            _currentIndexBufferRegion = indexBufferRegion;
            _currentVertexBuffer = vertexBuffer;
            _currentVertexBufferRegion = vertexBufferRegion;
            _cachedDrawData = drawData;
            currentCmdList->End();

            _cmdListCache.emplace_back(CachedCmdListObject{currentCmdList, _defaultFramePersistenceCount});

            return true;
        }

        void InitialiseMouseClickAction()
        {
            auto* action = _inputProvider->FindInputActionForKey("LeftMouseButton");
            if (!action)
            {
                _logger.logWarning("Missing Left Mouse Button binding! Adding...");
                unused(_inputProvider->AddInputAction("LeftClick", "LeftMouseButton"));
                action = _inputProvider->FindInputActionForKey("LeftMouseButton");
            }

            _mouseInputAction = *action;
        }

        void Draw(std::shared_ptr<Graphics::GraphicsCmdList<TGraphicsBackend>> currentCmdList)
        {
            if (!_drawEnabled)
                return;

            auto drawData = _cachedDrawData;

            auto graphicsSurface = _graphicsDevice->GetSurface();
            float surfaceWidth = graphicsSurface->GetWidth();
            float surfaceHeight = graphicsSurface->GetHeight();

            int32_t globalVertexOffset = 0;
            int32_t globalIndexOffset = 0;

            ImVec2 clippingOffset = drawData->DisplayPos;
            ImVec2 clippingScale = drawData->FramebufferScale;

            // Bind the Vertex Buffers and the index buffer region
            std::array<std::reference_wrapper<const std::shared_ptr<GraphicsBuffer<TGraphicsBackend>>>, 1> buffers{
                std::cref(_currentVertexBuffer)};
            auto currentOffset = _currentVertexBufferRegion->GetOffset();
            auto currentIndexBufferRegion = _currentIndexBufferRegion;
            std::array<size_t, 1> offsets{currentOffset};

            ViewportInfo viewportInfoStruct{};
            viewportInfoStruct.x = 0;
            viewportInfoStruct.y = 0;
            viewportInfoStruct.width = surfaceWidth;
            viewportInfoStruct.height = surfaceHeight;
            viewportInfoStruct.minDepth = 0.0f;
            viewportInfoStruct.maxDepth = 1.0f;

            currentCmdList->CmdSetViewport(viewportInfoStruct);

            currentCmdList->CmdBindPipeline(_pipeline);
            currentCmdList->CmdBindVertexBuffers(0, 1, buffers, offsets);
            currentCmdList->CmdBindIndexBuffer(_currentIndexBufferRegion, IndexType::UInt16);

            float scale[2];
            scale[0] = 2.0f / drawData->DisplaySize.x;
            scale[1] = 2.0f / drawData->DisplaySize.y;
            float translate[2];
            translate[0] = -1.0f - drawData->DisplayPos.x * scale[0];
            translate[1] = -1.0f - drawData->DisplayPos.y * scale[1];
            NovelRT::Utilities::Span<float> scaleSpan(scale);
            NovelRT::Utilities::Span<float> translateSpan(translate);

            currentCmdList->CmdPushConstants(_pipelineSignature, ShaderProgramVisibility::Vertex, 0,
                                             NovelRT::Utilities::SpanCast<uint8_t>(scaleSpan));
            currentCmdList->CmdPushConstants(_pipelineSignature, ShaderProgramVisibility::Vertex, sizeof(float) * 2,
                                             NovelRT::Utilities::SpanCast<uint8_t>(translateSpan));

            currentCmdList->CmdSetScissor(NovelRT::Maths::GeoVector2F::Zero(),
                                          NovelRT::Maths::GeoVector2F(surfaceWidth, surfaceHeight));

            for (int n = 0; n < drawData->CmdListsCount; n++)
            {
                const ImDrawList* list = drawData->CmdLists[n];
                for (int cmdIndex = 0; cmdIndex < list->CmdBuffer.Size; cmdIndex++)
                {
                    const ImDrawCmd* drawCommand = &list->CmdBuffer[cmdIndex];
                    if (drawCommand->UserCallback != nullptr)
                    {
                        drawCommand->UserCallback(list, drawCommand);
                    }
                    else
                    {

                        // Project scissor/clipping rectangles into framebuffer space
                        ImVec2 clippingMin((drawCommand->ClipRect.x - clippingOffset.x) * clippingScale.x,
                                           (drawCommand->ClipRect.y - clippingOffset.y) * clippingScale.y);
                        ImVec2 clippingMax((drawCommand->ClipRect.z - clippingOffset.x) * clippingScale.x,
                                           (drawCommand->ClipRect.w - clippingOffset.y) * clippingScale.y);

                        // Clamp to viewport as vkCmdSetScissor() won't accept values that are off bounds
                        if (clippingMin.x < 0.0f)
                        {
                            clippingMin.x = 0.0f;
                        }
                        if (clippingMin.y < 0.0f)
                        {
                            clippingMin.y = 0.0f;
                        }
                        if (clippingMax.x > surfaceWidth)
                        {
                            clippingMax.x = surfaceWidth;
                        }
                        if (clippingMax.y > surfaceHeight)
                        {
                            clippingMax.y = (float)surfaceHeight;
                        }
                        if (clippingMax.x <= clippingMin.x || clippingMax.y <= clippingMin.y)
                            continue;

                        // Apply scissor/clipping rectangle
                        currentCmdList->CmdSetScissor(NovelRT::Maths::GeoVector2F(clippingMin.x, clippingMin.y),
                                                      NovelRT::Maths::GeoVector2F((clippingMax.x - clippingMin.x),
                                                                                  (clippingMax.y - clippingMin.y)));

                        // Bind DescriptorSet with font or user texture

                        auto it = _textureMap.find(drawCommand->GetTexID());
                        if (it == _textureMap.end())
                            continue; // TODO: this should probably warn

                        std::vector<std::shared_ptr<GraphicsResourceMemoryRegion<GraphicsResource, TGraphicsBackend>>>
                            inputResourceRegions{it->second.region};

                        // Specify the descriptor set data
                        auto descriptorSetData = _pipeline->CreateDescriptorSet();
                        descriptorSetData->AddMemoryRegionsToInputs(inputResourceRegions);
                        descriptorSetData->UpdateDescriptorSetData();

                        _descriptorSetCache.emplace_back(
                            CachedDescriptorSetObject{descriptorSetData, _defaultFramePersistenceCount});

                        // Bind the descriptor set
                        std::array<
                            std::reference_wrapper<const std::shared_ptr<GraphicsDescriptorSet<TGraphicsBackend>>>, 1>
                            descriptorData{std::cref(descriptorSetData)};

                        currentCmdList->CmdBindDescriptorSets(descriptorData);

                        currentCmdList->CmdDrawIndexed(
                            drawCommand->ElemCount, 1,
                            drawCommand->IdxOffset + static_cast<uint32_t>(globalIndexOffset),
                            drawCommand->VtxOffset + static_cast<uint32_t>(globalVertexOffset), 0);
                    }
                }

                globalIndexOffset += list->IdxBuffer.Size;
                globalVertexOffset += list->VtxBuffer.Size;
            }

            // Reset clipping rect as per imgui
            currentCmdList->CmdSetScissor(NovelRT::Maths::GeoVector2F::Zero(),
                                          NovelRT::Maths::GeoVector2F(surfaceWidth, surfaceHeight));
        }

        std::shared_ptr<Graphics::GraphicsRenderPass<TGraphicsBackend>> GetDedicatedRenderPass()
        {
            return _renderpass;
        }

        inline void UploadFontData(std::shared_ptr<Graphics::GraphicsCmdList<TGraphicsBackend>> cmdList)
        {
            uint8_t* pixels;
            int32_t width;
            int32_t height;
            auto& io = ::ImGui::GetIO();
            io.Fonts->GetTexDataAsRGBA32(&pixels, &width, &height);

            // Create the texture
            auto textureCreateInfo = GraphicsTextureCreateInfo{GraphicsTextureAddressMode::Repeat,
                                                               GraphicsTextureKind::TwoDimensional,
                                                               GraphicsResourceAccess::None,
                                                               GraphicsResourceAccess::ReadWrite,
                                                               static_cast<uint32_t>(width),
                                                               static_cast<uint32_t>(height),
                                                               1,
                                                               GraphicsMemoryRegionAllocationFlags::None,
                                                               TexelFormat::R8G8B8A8_UNORM};
            auto texture2D = _memoryAllocator->CreateTexture(textureCreateInfo);

            GraphicsBufferCreateInfo bufferCreateInfo{};
            bufferCreateInfo.cpuAccessKind = GraphicsResourceAccess::Write;
            bufferCreateInfo.gpuAccessKind = GraphicsResourceAccess::Read;
            bufferCreateInfo.size = texture2D->GetSize();

            // Create Texture Staging Buffer
            auto textureStagingBuffer = _memoryAllocator->CreateBuffer(bufferCreateInfo);

            // Begin commands
            // context->BeginFrame();

            // Allocate region based on size of texture
            auto texture2DRegion = texture2D->Allocate(texture2D->GetSize(), 4);

            // Create a staging buffer region for texture
            auto stagingBufferRegion = textureStagingBuffer->Allocate(texture2D->GetSize(), 4);
            auto textureData = textureStagingBuffer->template Map<uint8_t>(stagingBufferRegion);

            // Write the data over before copying
            auto pixelSpan = NovelRT::Utilities::Span<const uint8_t>(pixels, static_cast<size_t>(width * height * 4));
            // memcpy(textureData.data(), pixels, (width * height) * sizeof(char) * 4);
            NovelRT::Utilities::Memory::Copy(pixelSpan, textureData);
            textureStagingBuffer->UnmapAndWrite(stagingBufferRegion);

            // Set texture ID so that ImGui can refer back to proper id during render
            io.Fonts->SetTexID(0);

            // Send the data to GPU
            cmdList->Begin();
            cmdList->CmdTransitionTextureTo(texture2D, ImageLayout::Undefined, ImageLayout::DstTransfer,
                                            GraphicsMemoryAccessMode::None, GraphicsMemoryAccessMode::TransferWrite,
                                            GraphicsPipelineVisibility::TopOfPipe,
                                            GraphicsPipelineVisibility::Transfer);
            cmdList->CmdCopy(texture2D, stagingBufferRegion);
            cmdList->CmdTransitionTextureTo(texture2D, ImageLayout::DstTransfer, ImageLayout::ShaderReadOnlyOptimal,
                                            GraphicsMemoryAccessMode::TransferWrite, GraphicsMemoryAccessMode::None,
                                            GraphicsPipelineVisibility::Transfer,
                                            GraphicsPipelineVisibility::BottomOfPipe);
            cmdList->End();

            // End Frame
            // context->EndFrame();
            std::vector<std::shared_ptr<NovelRT::Graphics::GraphicsCmdList<TGraphicsBackend>>> lists{cmdList};
            _graphicsDevice->QueueSubmit(lists);
            _graphicsDevice->WaitForIdle();

            _textureMap[0] = {std::move(texture2D), std::move(texture2DRegion)};
            _logger.logDebug("Uploaded font data to GPU successfully.");
        }
    };
}
