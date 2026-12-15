// Adapted from imgui_impl_sdlgpu3.cpp of Dear ImGui 1.93.0.
// MIT, Copyright (c) 2014-2026 Omar Cornut.
#pragma once
#include "imgui.h"
#include "../src/gfx_gpu.h"

struct ImGui_ImplGfx_InitInfo
{
    GfxDevice* Device;
    GfxTextureFormat ColorTargetFormat;
};

struct ImGui_ImplGfx_FrameBuffer
{
    GfxBuffer* Buffer;
    GfxTransfer* Transfer;
    unsigned Size;
};

struct ImGui_ImplGfx_FrameData
{
    ImGui_ImplGfx_FrameBuffer Vertices, Indices;
    bool Ready;
};

struct ImGui_ImplGfx_RenderState
{
    GfxDevice* Device;
};

struct ImGui_ImplGfx_Data
{
    ImGui_ImplGfx_InitInfo InitInfo;
    ImGui_ImplGfx_RenderState* RenderState;
    GfxSampler* CurrentSampler; // GX picture callbacks may override this per draw.
    GfxSampler *TexSamplerLinear, *TexSamplerNearest;
    GfxShader *VertexShader, *FragmentShader;
    GfxPipeline* Pipeline;
    GfxTransfer* TexTransferBuffer;
    unsigned TexTransferBufferSize;
    ImGui_ImplGfx_FrameData MainWindowFrameData;
};

bool ImGui_ImplGfx_Init(const ImGui_ImplGfx_InitInfo* info);
void ImGui_ImplGfx_Shutdown();
void ImGui_ImplGfx_NewFrame();
void ImGui_ImplGfx_UpdateTexture(ImTextureData*);
void ImGui_ImplGfx_PrepareDrawData(ImDrawData*, GfxCmd*);
void ImGui_ImplGfx_RenderDrawData(ImDrawData*, GfxCmd*, GfxPass*, GfxPipeline* pipeline = nullptr);
void ImGui_ImplGfx_SetupRenderState(ImDrawData*, GfxPipeline*, GfxCmd*, GfxPass*, ImGui_ImplGfx_FrameData*, int fb_width, int fb_height);
ImGui_ImplGfx_Data* ImGui_ImplGfx_GetBackendData();
// Caller owns the returned pipeline.
GfxPipeline* ImGui_ImplGfx_CreatePipeline(GfxTextureFormat format);
