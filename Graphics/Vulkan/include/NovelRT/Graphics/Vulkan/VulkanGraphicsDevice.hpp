#pragma once

// Copyright © Matt Jones and Contributors. Licensed under the MIT Licence (MIT). See LICENCE.md in the repository root
// for more information.

#include <oneapi/tbb/mutex.h>

#include <NovelRT/Graphics/FeatureProviderExtensionGroup.hpp>
#include <NovelRT/Graphics/GraphicsDevice.hpp>
#include <NovelRT/Graphics/GraphicsSwapchain.hpp>
#include <NovelRT/Graphics/Vulkan/QueueFamilyIndices.hpp>
#include <NovelRT/Logging/LoggingService.hpp>
#include <NovelRT/Threading/VolatileState.hpp>
#include <NovelRT/Utilities/Lazy.hpp>

#include <cstdint>
#include <limits>
#include <memory>

#include <vulkan/vulkan.h>

namespace NovelRT::Graphics::Vulkan
{
    struct VulkanGraphicsBackend;
}

namespace NovelRT::Graphics
{
    template<>
    class GraphicsDevice<Vulkan::VulkanGraphicsBackend>
        : public std::enable_shared_from_this<GraphicsDevice<Vulkan::VulkanGraphicsBackend>>
    {
    private:
        std::shared_ptr<GraphicsAdapter<Vulkan::VulkanGraphicsBackend>> _adapter;
        std::shared_ptr<GraphicsSurfaceContext<Vulkan::VulkanGraphicsBackend>> _surfaceContext;

        Logging::LoggingService _logger;

        VkSurfaceKHR _surface;

        std::vector<std::string> _finalEnabledExtensionList;

        NovelRT::Utilities::Lazy<VkDevice> _device;

        VkQueue _graphicsQueue;
        VkQueue _presentQueue;
        VkQueue _transferQueue;

        NovelRT::Utilities::Lazy<std::shared_ptr<GraphicsSwapchain<Vulkan::VulkanGraphicsBackend>>> _vulkanSwapchain;

        Vulkan::QueueFamilyIndices _indicesData;

        std::unique_ptr<tbb::mutex> _queueSubmitMutex;

        Threading::VolatileState _state;

        void OnGraphicsSurfaceSizeChanged(Maths::GeoVector2F newSize);

        [[nodiscard]] std::vector<std::string> GetFinalPhysicalDeviceExtensionSet(
            std::vector<FeatureProviderExtensionGroup> requiredDeviceExtensions,
            std::vector<FeatureProviderExtensionGroup> optionalDeviceExtensions) const;
        VkDevice CreateLogicalDevice(std::vector<FeatureProviderExtensionGroup> requiredDeviceExtensions,
                                     std::vector<FeatureProviderExtensionGroup> optionalDeviceExtensions);

    public:
        GraphicsDevice(std::shared_ptr<GraphicsAdapter<Vulkan::VulkanGraphicsBackend>> adapter,
                       std::shared_ptr<GraphicsSurfaceContext<Vulkan::VulkanGraphicsBackend>> surfaceContext,
                       std::vector<FeatureProviderExtensionGroup> requiredDeviceExtensions,
                       std::vector<FeatureProviderExtensionGroup> optionalDeviceExtensions);

        ~GraphicsDevice();

        [[nodiscard]] std::shared_ptr<GraphicsAdapter<Vulkan::VulkanGraphicsBackend>> GetAdapter() const;

        [[nodiscard]] std::shared_ptr<GraphicsSwapchain<Vulkan::VulkanGraphicsBackend>> GetSwapchain() const;

        [[nodiscard]] std::shared_ptr<IGraphicsSurface> GetSurface() const noexcept;

        [[nodiscard]] std::shared_ptr<GraphicsSurfaceContext<Vulkan::VulkanGraphicsBackend>> GetSurfaceContext()
            const noexcept;

        [[nodiscard]] std::shared_ptr<GraphicsSemaphore<Vulkan::VulkanGraphicsBackend>> CreateSemaphore(
            uint64_t initialValue = std::numeric_limits<uint64_t>::max());

        [[nodiscard]] std::shared_ptr<GraphicsPipeline<Vulkan::VulkanGraphicsBackend>> CreatePipeline(
            std::shared_ptr<GraphicsPipelineSignature<Vulkan::VulkanGraphicsBackend>> signature,
            std::shared_ptr<ShaderProgram<Vulkan::VulkanGraphicsBackend>> vertexShader,
            std::shared_ptr<ShaderProgram<Vulkan::VulkanGraphicsBackend>> pixelShader,
            std::shared_ptr<GraphicsRenderPass<Vulkan::VulkanGraphicsBackend>> renderPass,
            bool imguiRenderMode = false);

        [[nodiscard]] std::shared_ptr<GraphicsPipelineSignature<Vulkan::VulkanGraphicsBackend>> CreatePipelineSignature(
            GraphicsPipelineBlendFactor srcBlendFactor,
            GraphicsPipelineBlendFactor dstBlendFactor,
            NovelRT::Utilities::Span<GraphicsPipelineInput> inputs,
            NovelRT::Utilities::Span<GraphicsPipelineResource> resources,
            NovelRT::Utilities::Span<GraphicsPushConstantRange> pushConstantRanges);

        [[nodiscard]] std::shared_ptr<ShaderProgram<Vulkan::VulkanGraphicsBackend>> CreateShaderProgram(
            std::string entryPointName,
            ShaderProgramKind kind,
            NovelRT::Utilities::Span<uint8_t> byteData);

        [[nodiscard]] std::shared_ptr<GraphicsContext<Vulkan::VulkanGraphicsBackend>> CreateGraphicsContext();
        [[nodiscard]] std::shared_ptr<GraphicsContext<Vulkan::VulkanGraphicsBackend>> CreateTransferContext();

        [[nodiscard]] std::shared_ptr<GraphicsRenderTarget<Vulkan::VulkanGraphicsBackend>> CreateRenderTarget(
            std::shared_ptr<GraphicsSwapchainImage<Vulkan::VulkanGraphicsBackend>> swapchainImage,
            std::shared_ptr<GraphicsRenderPass<Vulkan::VulkanGraphicsBackend>> renderPass,
            uint32_t width,
            uint32_t height);

        [[nodiscard]] std::shared_ptr<GraphicsRenderTarget<Vulkan::VulkanGraphicsBackend>> CreateRenderTarget(
            std::shared_ptr<GraphicsTexture<Vulkan::VulkanGraphicsBackend>> texture,
            std::shared_ptr<GraphicsRenderPass<Vulkan::VulkanGraphicsBackend>> renderPass,
            uint32_t width,
            uint32_t height);

        [[nodiscard]] std::shared_ptr<GraphicsSwapchainImage<Vulkan::VulkanGraphicsBackend>> BeginFrame();
        void EndFrame();

        void QueueSubmit(
            NovelRT::Utilities::Span<std::shared_ptr<GraphicsCmdList<Vulkan::VulkanGraphicsBackend>>> cmdLists);

        void QueueSubmit(
            NovelRT::Utilities::Span<std::shared_ptr<GraphicsCmdList<Vulkan::VulkanGraphicsBackend>>> cmdLists,
            NovelRT::Utilities::Span<std::pair<std::shared_ptr<GraphicsSemaphore<Vulkan::VulkanGraphicsBackend>>,
                                               uint64_t>> semaphoresToSignal);
        void QueueSubmit(
            NovelRT::Utilities::Span<std::pair<std::shared_ptr<GraphicsSemaphore<Vulkan::VulkanGraphicsBackend>>,
                                               uint64_t>> semaphoresToWait,
            NovelRT::Utilities::Span<std::shared_ptr<GraphicsCmdList<Vulkan::VulkanGraphicsBackend>>> cmdLists,
            NovelRT::Utilities::Span<std::pair<std::shared_ptr<GraphicsSemaphore<Vulkan::VulkanGraphicsBackend>>,
                                               uint64_t>> semaphoresToSignal);

        void WaitForIdle();

        [[nodiscard]] VkQueue GetVulkanTransferQueue() const noexcept;
        [[nodiscard]] VkQueue GetVulkanPresentQueue() const noexcept;
        [[nodiscard]] VkQueue GetVulkanGraphicsQueue() const noexcept;
        [[nodiscard]] VkDevice GetVulkanDevice() const;

        [[nodiscard]] std::span<const std::string> GetEnabledExtensions();

        [[nodiscard]] const Vulkan::QueueFamilyIndices& GetIndicesData() const noexcept;

        [[nodiscard]] std::shared_ptr<GraphicsRenderPass<Vulkan::VulkanGraphicsBackend>> CreateRenderPass(
            const GraphicsRenderPassDescription& description);
    };
}
