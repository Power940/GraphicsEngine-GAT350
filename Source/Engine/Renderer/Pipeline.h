#pragma once
#include <Resources/Resource.h>

#include <SDL3/SDL.h>
#include <vector>

namespace STR_FALL
{
    class Shader;


    class Pipeline : public Resource
    {
    public:
        ~Pipeline();

        bool Create(const Shader& vertexShader, const Shader& fragmentShader, SDL_GPUDevice* gpuDevice, SDL_Window* window);
        bool Recreate(const Shader& vertexShader, const Shader& fragmentShader, SDL_Window* window);

        void AddVertexBuffer(uint32_t pitch);
        void AddVertexAttribute(uint32_t location, SDL_GPUVertexElementFormat format, uint32_t offset);

        friend class Renderer;

        void UpdateGui()
        {
            std::string nameString = "Name: " + m_name;
            ImGui::Text(nameString.c_str());
        }

        SDL_GPUCullMode m_cullMode = SDL_GPUCullMode::SDL_GPU_CULLMODE_BACK;
        bool m_useDepthTest = true;

    private:
        SDL_GPUDevice* m_GPUDevice = nullptr;
        SDL_GPUGraphicsPipeline* m_GPUPipeline = nullptr;

        std::vector<SDL_GPUVertexBufferDescription> m_vertexBufferDescriptions;
        std::vector<SDL_GPUVertexAttribute> m_vertexAttributes;
    };
}