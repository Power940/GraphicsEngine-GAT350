#include "StarFallEngine.h"
#include "Core/BatchRunner.h"
#include <Input/Input.h>
#include <Framework/Scene.h>
#include "Core/Helper.h"

#define GLM_ENABLE_EXPERIMENTAL
#include <Framework/GameObject.h>
#include <Renderer/Shader.h>
#include <Renderer/Material.h>
#include <Resources/ResourceManager.h>

//#define RTT
#define POST_PROCESS


using namespace STR_FALL;

int constexpr WINDOW_WIDTH = 1920;
int constexpr WINDOW_HEIGHT = 1080;
float constexpr moonsDistFromCenter = 25.0f;
glm::vec3 constexpr moonsCenter = glm::vec3(0.0f, 27.5f, 10.0f);
float constexpr moonsSpeed = 0.25f;


int main()
{
    SetWorkingDirectory("Assets");

    int initCode = STR_Engine::Get().Initialize("Super Epic Graphic Test", WINDOW_WIDTH, WINDOW_HEIGHT);
    std::cout << "INIT_CODE: " << initCode << std::endl;
    Renderer& renderer = STR_Engine::Get().m_renderer;
    SeedRandom();
    STR_Engine::Get().m_input.LockHideMouse(renderer.GetWindow());

    RunBatch(
        SOLUTION_DIR "Tools\\compile_shaders.bat",
        { SOLUTION_DIR "Shaders", SOLUTION_DIR "Build\\Assets\\shaders" },
        true
    );


    auto colorTexture = std::make_shared<Texture>();
    auto depthTexture = std::make_shared<Texture>();
    colorTexture->Create(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_GPU_TEXTUREFORMAT_B8G8R8A8_UNORM,
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        renderer
    );
    depthTexture->Create(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        renderer
    );
    colorTexture->m_name = "RTT_Color";
    depthTexture->m_name = "RTT_Depth";

    ResourceManager::ResManager().AddRes("render_texture", colorTexture);
    ResourceManager::ResManager().AddRes("render_texture_depth", depthTexture);

    
    Scene s;
    s.Load("scenes/scene.json");

    for (int i = 0; i < 20; i++)
    {
        std::unique_ptr<GameObject> temp1 = Factory::Instance().Create<GameObject>("protoTree");
        temp1->IncrementTransformPos(glm::vec3(RandomFloat(50.0f, -50.0f), 0, RandomFloat(50.0f, -50.0f)));
        s.AddObject(std::move(temp1));

        std::unique_ptr<GameObject> temp2 = Factory::Instance().Create<GameObject>("protoVineTree");
        temp2->IncrementTransformPos(glm::vec3(RandomFloat(50.0f, -50.0f), 0, RandomFloat(50.0f, -50.0f)));
        s.AddObject(std::move(temp2));
    }

    for (int i = 0; i < 10; i++)
    {
        std::unique_ptr<GameObject> temp1 = Factory::Instance().Create<GameObject>("protoFox");
        temp1->IncrementTransformPos(glm::vec3(RandomFloat(50.0f, -50.0f), 0, RandomFloat(50.0f, -50.0f)));
        temp1->SetTransformRotation(glm::vec3(0, RandomFloat(F_PI2, 0.0f), 0));
        s.AddObject(std::move(temp1));
    }

    std::unique_ptr<GameObject> moon1 = Factory::Instance().Create<GameObject>("protoMoon");
    std::unique_ptr<GameObject> moon2 = Factory::Instance().Create<GameObject>("protoMoon");
    GameObject* moon1ptr = moon1.get();
    GameObject* moon2ptr = s.GetObjectName<GameObject>("reflection");
    GameObject* moon3ptr = moon2.get();
    GameObject* moon4ptr = s.GetObjectName<GameObject>("refraction");
    s.AddObject(std::move(moon1));
    s.AddObject(std::move(moon2));




    SDL_Event SDLEvent;
    bool quit = false;
    
    while (!quit) {
        while (SDL_PollEvent(&SDLEvent)) {

            STR_Engine::Get().m_editor.ProcessEvent(SDLEvent);

            if (SDLEvent.type == SDL_EVENT_QUIT)
            {
                quit = true;
                break;
            }
            if (SDLEvent.type == SDL_EVENT_MOUSE_MOTION)
            {
                if (STR_Engine::Get().m_input.IsMouseLocked())
                {
                    STR_Engine::Get().m_input.SetMouseRelative(SDLEvent.motion.xrel, SDLEvent.motion.yrel);
                }
            }
        }

        STR_Engine::Get().Update();
        float time = STR_Engine::Get().m_time.GetTime();
        float dt = STR_Engine::Get().m_time.GetDeltaTime();
        s.Update(dt);


        moon1ptr->SetTransform(moonsCenter + glm::vec3(sinf(time * moonsSpeed) * moonsDistFromCenter, 0.0f, cosf(time * moonsSpeed) * moonsDistFromCenter));
        moon2ptr->SetTransform(moonsCenter + glm::vec3(sinf(time * moonsSpeed + F_HPI) * moonsDistFromCenter, 0.0f, cosf(time * moonsSpeed + F_HPI) * moonsDistFromCenter));
        moon3ptr->SetTransform(moonsCenter + glm::vec3(sinf(time * moonsSpeed + F_PI) * moonsDistFromCenter, 0.0f, cosf(time * moonsSpeed + F_PI) * moonsDistFromCenter));
        moon4ptr->SetTransform(moonsCenter + glm::vec3(sinf(time * moonsSpeed + F_HPI3) * moonsDistFromCenter, 0.0f, cosf(time * moonsSpeed + F_HPI3) * moonsDistFromCenter));


        if (STR_Engine::Get().m_input.GetKeyPressed(Input::KeyCodes::VK_ESCAPE))
        {
            STR_Engine::Get().m_input.UnlockShowMouse(STR_Engine::Get().m_renderer.GetWindow());
        }
        if (STR_Engine::Get().m_input.GetKeyPressed(Input::KeyCodes::VK_LALT))
        {
            STR_Engine::Get().m_input.LockHideMouse(STR_Engine::Get().m_renderer.GetWindow());
        }
        if (STR_Engine::Get().m_input.GetKeyPressed(Input::KeyCodes::VK_P))
        {
            glm::vec3 cam = s.GetObjectName<GameObject>("camera")->m_transform.m_pos;
            MultiPrintln(" | ", cam.x, cam.y, cam.z);
        }
        if (STR_Engine::Get().m_input.GetKeyPressed(Input::KeyCodes::VK_R))
        {
            RunBatch(
                SOLUTION_DIR "Tools\\compile_shaders.bat",
                { SOLUTION_DIR "Shaders", SOLUTION_DIR "Build\\Assets\\shaders" },
                true
            );
            for (Shader* shader : ResourceManager::ResManager().GetAllOfType<Shader>())
            {
                shader->Reload();
            }
            for (Material* shader : ResourceManager::ResManager().GetAllOfType<Material>())
            {
                shader->RecreatePipeline(renderer.GetWindow());
            }
        }

        STR_Engine::Get().m_editor.BeginFrame();
        STR_Engine::Get().m_editor.Update(s);

#ifdef RTT

        if (renderer.BeginFrame())
        {
            s.GetObjectName<GameObject>("cameraA")->m_active = false;
            s.GetObjectName<GameObject>("cameraB")->m_active = true;
            s.GetObjectName<GameObject>("Cube")->m_active = false;

            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            s.Draw(renderer);
            STR_Engine::Get().m_renderer.EndRenderPass();

            s.GetObjectName<GameObject>("cameraA")->m_active = true;
            s.GetObjectName<GameObject>("cameraB")->m_active = false;
            s.GetObjectName<GameObject>("Cube")->m_active = true;

            renderer.BeginRenderPass();
            s.Draw(renderer);
            STR_Engine::Get().m_renderer.EndRenderPass();

            STR_Engine::Get().m_editor.Draw(renderer);

            renderer.EndFrame();
        }

#elif defined POST_PROCESS

        if (renderer.BeginFrame())
        {
            renderer.BeginRenderPass(*colorTexture, *depthTexture);
            s.GetObjectName<GameObject>("PostProcess")->m_active = false;
            s.Draw(renderer);
            STR_Engine::Get().m_renderer.EndRenderPass();

            renderer.BeginRenderPass();
            s.GetObjectName<GameObject>("PostProcess")->m_active = true;
            s.GetObjectName<GameObject>("PostProcess")->Draw(renderer);
            STR_Engine::Get().m_renderer.EndRenderPass();

            STR_Engine::Get().m_editor.Draw(renderer);

            renderer.EndFrame();
        }

#else

        if (renderer.BeginFrame())
        {
            renderer.BeginRenderPass();

            s.Draw(renderer);

            STR_Engine::Get().m_renderer.EndRenderPass();
            STR_Engine::Get().m_editor.Draw(renderer);

            renderer.EndFrame();
        }

#endif

        STR_Engine::Get().m_input.SetMouseRelative(0.0f, 0.0f);
    }

    STR_Engine::Get().Shutdown();
    
    return 0;
}