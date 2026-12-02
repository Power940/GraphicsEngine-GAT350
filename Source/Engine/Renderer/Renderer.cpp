#include "pch.h"
#include "Renderer.h"
#include "Renderer/Pipeline.h"
#include "Renderer/VertexBuffer.h"
#include "Renderer/IndexBuffer.h"
#include "Renderer/Texture.h"
#include "MaterialInstance.h"


namespace STR_FALL
{
    bool Renderer::Initialize(const char* name, int WINDOW_WIDTH, int WINDOW_HEIGHT)
    {
        m_WINDOW_WIDTH = WINDOW_WIDTH;
        m_WINDOW_HEIGHT = WINDOW_HEIGHT;
        m_ASPECT = static_cast<float>(m_WINDOW_WIDTH) / m_WINDOW_HEIGHT;

        SDL_Init(SDL_INIT_VIDEO);

        m_window = SDL_CreateWindow(name, m_WINDOW_WIDTH, m_WINDOW_HEIGHT, 0);
        if (m_window == nullptr) {
            std::cerr << "SDL_CreateWindow Error: " << SDL_GetError() << std::endl;
            SDL_Quit();
            return false;
        }

        SDL_SetHint(SDL_HINT_GPU_DRIVER, "vulkan"); // Not needed but figured might as well add it just incase something breaks
        SDL_GPUShaderFormat formats = SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL;
        m_GPUDevice = SDL_CreateGPUDevice(formats, true, nullptr);
        if (!m_GPUDevice)
        {
            std::cerr << "Failed to create GPU Device: " << SDL_GetError() << std::endl;
            SDL_DestroyWindow(m_window);
            SDL_Quit();
            return false;
        }

        SDL_ClaimWindowForGPUDevice(m_GPUDevice, m_window);
        std::cout << "GPU Driver Initialized: " << SDL_GetGPUDeviceDriver(m_GPUDevice) << std::endl;

        CreateDepthBuffer();

        return true;
    }
    void Renderer::ShutDown()
    {
        SDL_DestroyWindow(m_window);
        SDL_Quit();
    }

    void Renderer::SetPipeline(const Pipeline& pipeline) const { SDL_BindGPUGraphicsPipeline(m_GPURenderPass, pipeline.m_GPUPipeline); }
    void Renderer::SetVertexBuffer(const VertexBuffer& vertexBuffer) const
    {
        SDL_GPUBufferBinding binding{
            .buffer = vertexBuffer.m_GPUBuffer,
            .offset = 0
        };
        SDL_BindGPUVertexBuffers(m_GPURenderPass, 0, &binding, 1);
    }
    void Renderer::SetIndexBuffer(const IndexBuffer& indexBuffer) const
    {
        SDL_GPUBufferBinding binding{
            .buffer = indexBuffer.m_GPUBuffer,
            .offset = 0
        };
        SDL_BindGPUIndexBuffer(m_GPURenderPass, &binding, SDL_GPU_INDEXELEMENTSIZE_32BIT);
    }

    void Renderer::SetVertexUniforms(UniformSlot slot, const void* data, uint32_t size) const
    {
        SDL_PushGPUVertexUniformData(m_GPUCommandBuffer, static_cast<uint32_t>(slot), data, size);
    }
    void Renderer::SetFragmentUniforms(UniformSlot slot, const void* data, uint32_t size) const
    {
        SDL_PushGPUFragmentUniformData(m_GPUCommandBuffer, static_cast<uint32_t>(slot), data, size);
    }
    void Renderer::SetFragmentTexture(uint32_t slot, const Texture& texture) const
    {
        SDL_GPUTextureSamplerBinding binding
        {
            .texture = texture.m_GPUTexture,
            .sampler = texture.m_GPUSampler
        };

        SDL_BindGPUFragmentSamplers(m_GPURenderPass, slot, &binding, 1);
    }
    void Renderer::SetMaterial(const MaterialInstance& instance) const
    {
        SetPipeline(instance.GetMaterial().GetPipeline());
        instance.Bind(m_GPUCommandBuffer, m_GPURenderPass);
    }

    void Renderer::Draw(uint32_t vertexCount) { SDL_DrawGPUPrimitives(m_GPURenderPass, vertexCount, 1, 0, 0); }
    void Renderer::DrawIndex(const IndexBuffer& indexBuffer)
    {
        SDL_DrawGPUIndexedPrimitives(m_GPURenderPass, indexBuffer.GetIndexCount(), 1, 0, 0, 0);
    }

    bool Renderer::BeginFrame()
    {
        m_GPUCommandBuffer = SDL_AcquireGPUCommandBuffer(m_GPUDevice);
        if (!m_GPUCommandBuffer)
        {
            std::cerr << "Could not acquire command buffer: " << SDL_GetError() << std::endl;
            return false;
        }

        m_GPUSwapchainTexture = nullptr;
        if (!SDL_WaitAndAcquireGPUSwapchainTexture(m_GPUCommandBuffer, m_window, &m_GPUSwapchainTexture, nullptr, nullptr))
        {
            std::cerr << "Could not acquire swapchain texture: " << SDL_GetError() << std::endl;
            return false;
        }

        if (!m_GPUSwapchainTexture)
        {
            SDL_SubmitGPUCommandBuffer(m_GPUCommandBuffer);
            return false;
        }

        return true;
    }
    bool Renderer::EndFrame()
    {
        EndRenderPass();
        if (!SDL_SubmitGPUCommandBuffer(m_GPUCommandBuffer))
        {
            std::cerr << "Could not submit command buffer: " << SDL_GetError() << std::endl;
            return false;
        }
        m_GPUCommandBuffer = nullptr;
        m_GPUSwapchainTexture = nullptr;
        return true;
    }

    void Renderer::BeginRenderPass()
    {
        if (m_GPUSwapchainTexture)
        {
            // configure the color target attachments (This handles clearing the screen)
            SDL_GPUColorTargetInfo color_target_info{
                .texture = m_GPUSwapchainTexture,
                .clear_color = SDL_FColor{ m_clearColor.x, m_clearColor.y, m_clearColor.z, 1.0f },
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
            };

            SDL_GPUDepthStencilTargetInfo depthTargetInfo{
                .texture = m_GPUDepthTexture,
                .clear_depth = 1.0f,
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_DONT_CARE,
                .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
                .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
            };

            m_GPURenderPass = SDL_BeginGPURenderPass(m_GPUCommandBuffer, &color_target_info, 1, &depthTargetInfo);
        }
    }
    void Renderer::BeginRenderPass(Texture& colorTexture, Texture& depthTexture)
    {
        if (m_GPUSwapchainTexture)
        {
            // configure the color target attachments (This handles clearing the screen)
            SDL_GPUColorTargetInfo color_target_info{
                .texture = colorTexture.GetGPUTexture(),
                .clear_color = SDL_FColor{ m_clearColor.x, m_clearColor.y, m_clearColor.z, 1.0f },
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_STORE,
            };

            SDL_GPUDepthStencilTargetInfo depthTargetInfo{
                .texture = depthTexture.GetGPUTexture(),
                .clear_depth = 1.0f,
                .load_op = SDL_GPU_LOADOP_CLEAR,
                .store_op = SDL_GPU_STOREOP_DONT_CARE,
                .stencil_load_op = SDL_GPU_LOADOP_DONT_CARE,
                .stencil_store_op = SDL_GPU_STOREOP_DONT_CARE,
            };

            m_GPURenderPass = SDL_BeginGPURenderPass(m_GPUCommandBuffer, &color_target_info, 1, &depthTargetInfo);
        }
    }
    void Renderer::EndRenderPass()
    {
        if (m_GPURenderPass)
        {
            SDL_EndGPURenderPass(m_GPURenderPass);
            m_GPURenderPass = nullptr;
        }
    }

    void Renderer::CreateDepthBuffer()
    {
        SDL_GPUTextureCreateInfo depthInfo{
            .type = SDL_GPU_TEXTURETYPE_2D,
            .format = SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
            .usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
            .width = static_cast<uint32_t>(m_WINDOW_WIDTH),
            .height = static_cast<uint32_t>(m_WINDOW_HEIGHT),
            .layer_count_or_depth = 1,
            .num_levels = 1,
            .sample_count = SDL_GPU_SAMPLECOUNT_1
        };

        m_GPUDepthTexture = SDL_CreateGPUTexture(m_GPUDevice, &depthInfo);
    }
}