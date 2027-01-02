#define GLM_FORCE_DEPTH_ZERO_TO_ONE
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <GLFW/glfw3.h>

#include "app.h"
#include "../core/Utilities.h"

#include <iostream>
#include <filesystem>

#include "Canvas.h"
#include "Prefab.h"

#include "Server.h"

#undef CreateWindow

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods);

//helper for reverse Z buffer
glm::mat4 infinitePerspectiveReversedZ(float fovRad, float aspect, float zNear) {
    float h = 1.0f / glm::tan(fovRad * 0.5f);
    float w = h / aspect;

    glm::mat4 result(0.0f);
    
    result[0][0] = w;
    result[1][1] = h;
    result[2][2] = 0.0f;
    result[2][3] = -1.0f;
    result[3][2] = zNear;
    
    return result;
}

App* GApp = nullptr;
App::App() {
    GApp = this;
}

void App::Init() {
    std::cout << "Enter IP To Connect To: "; std::cin >> m_ClientNetworkManager.IPToConnectTo;
    std::cout << "Enter Port To Connect To (usually 27015): "; std::cin >> m_ClientNetworkManager.PortToConnectTO; 
    std::cout << "Enter Display Name (must be maximum 32 characters long)"; std::cin >> m_ClientNetworkManager.playerName;

    m_ClientNetworkManager.InitializeNetwork();

    Window::InitGLFW();
    m_Window.MakeWindow("Voxel Slash", Width, Height, true);
    m_Window.MakeContext();
    glfwSetCursorPosCallback(m_Window.GetGLFWwindow(), mouse_callback);
    glfwSetKeyCallback(m_Window.GetGLFWwindow(), key_callback);
    glfwSetMouseButtonCallback(m_Window.GetGLFWwindow(), mouse_button_callback);

    m_Renderer.Init();

    m_FullscreenQuad.CreateFullscreenQuad();


    m_AudioManager.Init();

    
    //load textures
    m_TerrainAtlas.LoadFromFile("assets/Textures/TerrainAtlas.png");
    m_TerrainMRSAtlas.LoadFromFile("assets/Textures/TerrainMRSAtlas.png", true);
    
    //load the descriptor sets
    m_ChunkRenderer.StartDescriptors();

    //load shaders
    m_OpaqueShader.LoadShader("assets/Shaders/Opaque_vert.spv", "assets/Shaders/Opaque_frag.spv", PipelineType::Chunk);
    m_BorderShader.LoadShader("assets/Shaders/ChunkBorder_vert.spv", "assets/Shaders/ChunkBorder_frag.spv", PipelineType::BoxOutline);
    m_BoxOutlineShader.LoadShader("assets/Shaders/BoxOutline_vert.spv", "assets/Shaders/BoxOutline_frag.spv", PipelineType::BoxOutline);
    m_SkeletalMeshShader.LoadShader("assets/Shaders/SkeletalMeshShader_vert.spv", "assets/Shaders/SkeletalMeshShader_frag.spv", PipelineType::SkeletalMesh);
    m_UIShader.LoadShader("assets/Shaders/UIShader_vert.spv", "assets/Shaders/UIShader_frag.spv", PipelineType::UIShader);
    m_TextShader.LoadShader("assets/Shaders/TextShader_vert.spv", "assets/Shaders/TextShader_frag.spv", PipelineType::UIShader);
    m_LightingPass.LoadShader("assets/Shaders/LightingPass_vert.spv", "assets/Shaders/LightingPass_frag.spv", PipelineType::LightingPass);
    m_Renderer.LightShader = m_LightingPass.GetPipeline();

    RegisterAllBlocks();

    //to be deleted later
    m_TempMod = new ModInstance("Data");

    Canvas* titleScr = m_TempMod->GetAllCanvases()["TitleScreenHUD"];
    for(auto& N : titleScr->nodes) {
        if(N->m_Name == "SP Button") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                ServerProperties props = {"127.0.0.1", 27015};
                GApp->m_LocalServer = new Server;
                GApp->m_LocalServer->Create(props);
                GApp->m_LocalServer->m_ChunkManager.UpdateChunks(0, 0, 0);
                GApp->state = GameState::Multiplayer;
            };
        }

        if(N->m_Name == "MP Button") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                GApp->state = GameState::Multiplayer;
            };
        }

        if(N->m_Name == "DecrementLODCountButton") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                GApp->MaxLODLevel--;
                if(GApp->MaxLODLevel < 1) GApp->MaxLODLevel = 1;
            };
        }
        if(N->m_Name == "IncrementLODCountButton") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                GApp->MaxLODLevel++;
                if(GApp->MaxLODLevel > 6) GApp->MaxLODLevel = 6;
            };
        }
        if(N->m_Name == "DecrementRDButton") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                GApp->RenderDistance--;
                if(GApp->RenderDistance < 3) GApp->RenderDistance = 3;
            };
        }
        if(N->m_Name == "IncrementRDButton") {
            UIButton* btn = static_cast<UIButton*>(N->m_Element);
            btn->OnPress = []() {
                GApp->RenderDistance++;
                if(GApp->RenderDistance > 12) GApp->RenderDistance = 12;
            };
        }
    }

    Canvas* debugMenuHUD = m_TempMod->GetAllCanvases()["DebugMenuHUD"];
    for(auto& n : debugMenuHUD->nodes) {
        if(n->m_Name == "BackToMenu") {
            UIButton* btn = static_cast<UIButton*>(n->m_Element);
            btn->OnPress = []() {
                GApp->m_ClientNetworkManager.Disconnect();
                if(GApp->m_LocalServer) {
                    GApp->m_LocalServer->Terminate();
                    delete GApp->m_LocalServer;
                    GApp->m_LocalServer = nullptr;
                }
                GApp->state = GameState::MainMenu;
            };
        }
    }

    GContext->SingleImagePipeline = m_UIShader.GetPipeline();
    GContext->TextPipeline = m_TextShader.GetPipeline();
}
void App::Loop() {
    while(!m_Window.ShouldClose()) {
        m_Window.PollEvents();
        m_Window.StartFrame();

        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastTime;
        lastTime = currentFrame;

        switch(state) {
            case GameState::MainMenu: {
                m_Renderer.StartGPass();
                Canvas* titleScr = m_TempMod->GetAllCanvases()["TitleScreenHUD"];
                titleScr->Tick();
                for(auto& N : titleScr->nodes) {
                    if(N->m_Name == "LOD Count Text") {
                        UIText* txt = static_cast<UIText*>(N->m_Element);
                        txt->text = std::to_string(MaxLODLevel);
                    }
                    if(N->m_Name == "RD Text") {
                        UIText* txt = static_cast<UIText*>(N->m_Element);
                        txt->text = std::to_string(RenderDistance);
                    }
                }
                titleScr->Render(m_Renderer.GetFrameCommandBuffer(), GWindow->GetWindowWidth(), GWindow->GetWindowHeight());
                m_Renderer.EndGPass();

                m_Renderer.PerformLightPass(glm::vec3(0.0f));

                m_FullscreenQuad.SetTexture();  

                m_Window.StartFullscreenRender();
                m_FullscreenQuad.Draw();
                m_Window.EndFullscreenRender();
                break;
            }
            case GameState::Multiplayer: {
                if(GApp->m_ClientNetworkManager.connectState == ClientConnectionState::Disconnected) {
                    m_ClientNetworkManager.StartConnecting(m_ClientNetworkManager.IPToConnectTo.c_str(), m_ClientNetworkManager.PortToConnectTO);
                    WaitTime = 0.2f;
                }
                else if (GApp->m_ClientNetworkManager.connectState == ClientConnectionState::Connecting) {
                    if(WaitTime >= 0.2f) {
                        WaitTime = 0.0f;
                        GApp->m_ClientNetworkManager.RetryConnecting();
                    }
                    WaitTime += deltaTime;
                }
                else if (!m_MPWorld) {
                    m_MPWorld = new MPWorld;
                    WaitTime = 1.0f;
                }
                else {
                    if(WaitTime >= 1.0f) {
                        WaitTime = 0.0f;
                        m_ClientNetworkManager.SendHeartbeat();
                    }
                    WaitTime += deltaTime;
                    if(InputSnapshotWaitTime >= 0.016) {
                        InputSnapshotWaitTime = 0.0f;
                        m_ClientNetworkManager.SendInputSnapshot();
                    }
                    InputSnapshotWaitTime += deltaTime;

                    Canvas* debugMenuHUD = m_TempMod->GetAllCanvases()["DebugMenuHUD"];
                    debugMenuHUD->Tick();
                    m_MPWorld->m_ClientEntityManager.InterpolateCamera(deltaTime);

                    proj = infinitePerspectiveReversedZ(glm::radians(FOV), Width / static_cast<float>(Height), 0.1);
                    m_ChunkRenderer.SetViewProj(m_MPWorld->m_ClientEntityManager.GetViewMatrix(), proj);
                    
                    m_Renderer.StartGPass();
                    m_MPWorld->m_ClientChunkManager.RenderChunks();
                    {
                        glm::mat4 mat = glm::mat4(1.0f);
                        mat = glm::translate(glm::mat4(1.0f), (glm::vec3)m_MPWorld->m_ClientEntityManager.playerPos + glm::vec3(0.0f, 1.8f / 2.0f, 0.0f));
                        mat = glm::scale(mat, glm::vec3(0.5f, 1.8f, 0.5f));

                        m_BoxOutlineShader.Bind();
                        m_ChunkRenderer.SetTrans(mat);
                        VkDescriptorSet sets[] = { m_ChunkRenderer.GetChunksSet(GContext->currentFrame) };
                        vkCmdBindDescriptorSets(m_Renderer.GetFrameCommandBuffer(), VK_PIPELINE_BIND_POINT_GRAPHICS, m_ChunkRenderer.GetChunksPipelineLayout(), 0, 1, sets, 0, nullptr);
                        vkCmdDraw(m_Renderer.GetFrameCommandBuffer(), 24, 1, 0, 0);

                        glm::mat4 start = glm::mat4(1.0f);
	                    start = glm::translate(start, (glm::vec3)m_MPWorld->m_ClientEntityManager.playerPos);
	                    start = glm::rotate(start, glm::radians(m_MPWorld->m_ClientEntityManager.playerRot), glm::vec3(0.0f, 1.0f, 0.0f));
                        m_SkeletalMeshShader.Bind();
                        Prefab* pfb = m_TempMod->GetAllPrefabs()["Player_Prefab"];
                        pfb->Render(GRenderer->GetFrameCommandBuffer(), m_ChunkRenderer.GetChunksPipelineLayout(), start);
                    }
                    m_MPWorld->m_ClientEntityManager.RenderOtherEntities();

                    debugMenuHUD->Render(m_Renderer.GetFrameCommandBuffer(), GWindow->GetWindowWidth(), GWindow->GetWindowHeight());
                    m_Renderer.EndGPass();

                    m_Renderer.PerformLightPass(m_MPWorld->m_ClientEntityManager.GetCameraPosition());

                    m_FullscreenQuad.SetTexture();

                    m_Window.StartFullscreenRender();
                    m_FullscreenQuad.Draw();
                    m_Window.EndFullscreenRender();
                }
                break;
            }
        }
        m_Window.NextFrame();
    }
}
void App::Terminate() {
    vkDeviceWaitIdle(m_Renderer.GetDevice());

    m_BorderShader.UnloadShader();
    m_OpaqueShader.UnloadShader();

    m_ChunkRenderer.EndDescriptors();

    m_TerrainAtlas.Delete();

    m_AudioManager.Terminate();
    
    m_Renderer.Terminate();
    

    m_Window.DestroyContext();
    m_Window.DestroyWindow();
    Window::TerminateGLFW();

    m_ClientNetworkManager.ShutdownNetwork();
}

void App::RegisterAllBlocks() {
    BlockRegistery[BlockType::Air] = {{0, 0, 0, 0, 0, 0}};
    BlockRegistery[BlockType::Stone] = {{3, 3, 3, 3, 3, 3}};
    BlockRegistery[BlockType::Grass] = {{0, 2, 1, 1, 1, 1}};
    BlockRegistery[BlockType::Dirt] = {{2, 2, 2, 2, 2, 2}};
    BlockRegistery[BlockType::Wood] = {{6, 6, 5, 5, 5, 5}};
    BlockRegistery[BlockType::Leave] = {{7, 7, 7, 7, 7, 7}};
    BlockRegistery[BlockType::Snow] = {{8, 8, 8, 8, 8, 8}};
    BlockRegistery[BlockType::Ice] = {{9, 9, 9, 9, 9, 9}};
    BlockRegistery[BlockType::Brick] = {{10, 10, 10, 10, 10, 10}};
    BlockRegistery[BlockType::Water] = {{255, 255, 255, 255, 255, 255}};
}



bool firstMouse = false;
float lastX = 1280.0f/2.0f;
float lastY = 720.0f/2.0f;
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    (void)window; // Mark as intentionally unused

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    if(GApp->state == GameState::Multiplayer) GApp->m_MPWorld->m_ClientEntityManager.ProcessMouseInput(xoffset, yoffset);
}
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if(GApp->state == GameState::Multiplayer) {
        
    }
}
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if(GApp->state == GameState::Multiplayer && GApp->m_ClientNetworkManager.connectState == ClientConnectionState::Connected) {
        if(key == GLFW_KEY_SPACE) {
            if(action == GLFW_PRESS) {
                GApp->m_ClientNetworkManager.IsJumpInput = true;
            }
            else if(action == GLFW_RELEASE) {
                GApp->m_ClientNetworkManager.IsJumpInput = false;
            }
        }
        if(key == GLFW_KEY_W) {
            if(action == GLFW_PRESS) {
                GApp->m_ClientNetworkManager.IsForwardInput = true;
            }
            else if(action == GLFW_RELEASE) {
                GApp->m_ClientNetworkManager.IsForwardInput = false;
            }
        }
        if(key == GLFW_KEY_S) {
            if(action == GLFW_PRESS) {
                GApp->m_ClientNetworkManager.IsBackwardInput = true;
            }
            else if(action == GLFW_RELEASE) {
                GApp->m_ClientNetworkManager.IsBackwardInput = false;
            }
        }
        if(key == GLFW_KEY_A) {
            if(action == GLFW_PRESS) {
                GApp->m_ClientNetworkManager.IsLeftInput = true;
            }
            else if(action == GLFW_RELEASE) {
                GApp->m_ClientNetworkManager.IsLeftInput = false;
            }
        }
        if(key == GLFW_KEY_D) {
            if(action == GLFW_PRESS) {
                GApp->m_ClientNetworkManager.IsRightInput = true;
            }
            else if(action == GLFW_RELEASE) {
                GApp->m_ClientNetworkManager.IsRightInput = false;
            }
        }
    }
}
void App::processInput()
{
    if(glfwGetKey(m_Window.GetGLFWwindow(), GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if(!firstClick) {
            firstClick = true;
            if(glfwGetInputMode(m_Window.GetGLFWwindow(), GLFW_CURSOR) == GLFW_CURSOR_DISABLED) 
                glfwSetInputMode(m_Window.GetGLFWwindow(), GLFW_CURSOR, GLFW_CURSOR_NORMAL);
            else
                glfwSetInputMode(m_Window.GetGLFWwindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        }
    } else {
        firstClick = false;
    }
}