// Adapted from imgui_impl_sdlgpu3.cpp of Dear ImGui 1.93.0.
// MIT, Copyright (c) 2014-2026 Omar Cornut.
#include "imgui_impl_gfx.h"
#include "imgui_impl_sdlgpu3_shaders.h"
#include <cstring>

ImGui_ImplGfx_Data* ImGui_ImplGfx_GetBackendData()
{
    return ImGui::GetCurrentContext() ? static_cast<ImGui_ImplGfx_Data*>(ImGui::GetIO().BackendRendererUserData) : nullptr;
}

static void ResetRenderState(const ImDrawList*, const ImDrawCmd*) {} // Identifier for the render loop.
static void SetSamplerLinear(const ImDrawList*, const ImDrawCmd*)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    bd->CurrentSampler = bd->TexSamplerLinear;
}
static void SetSamplerNearest(const ImDrawList*, const ImDrawCmd*)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    bd->CurrentSampler = bd->TexSamplerNearest;
}

bool ImGui_ImplGfx_Init(const ImGui_ImplGfx_InitInfo* info)
{
    IMGUI_CHECKVERSION();
    ImGuiIO& io = ImGui::GetIO();
    IM_ASSERT(!io.BackendRendererUserData);
    if (!info || !info->Device || info->ColorTargetFormat == GFX_TEXTUREFORMAT_INVALID)
        return false;
    auto* bd = IM_NEW(ImGui_ImplGfx_Data)();
    bd->InitInfo = *info;
    io.BackendRendererUserData = bd;
    io.BackendRendererName = "imgui_impl_gfx";
    io.BackendFlags |= ImGuiBackendFlags_RendererHasVtxOffset | ImGuiBackendFlags_RendererHasTextures;
    auto& platform = ImGui::GetPlatformIO();
    platform.DrawCallback_ResetRenderState = ResetRenderState;
    platform.DrawCallback_SetSamplerLinear = SetSamplerLinear;
    platform.DrawCallback_SetSamplerNearest = SetSamplerNearest;
    return true;
}

GfxPipeline* ImGui_ImplGfx_CreatePipeline(GfxTextureFormat format)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    auto* device = bd->InitInfo.Device;
    GfxShaderInfo shader{};
    shader.format = GFX_SHADERFORMAT_SPIRV;
    shader.entrypoint = "main";
    if (!bd->VertexShader)
    {
        shader.stage = GFX_SHADERSTAGE_VERTEX;
        shader.num_uniform_buffers = 1;
        shader.code = spirv_vertex;
        shader.code_size = sizeof(spirv_vertex);
        bd->VertexShader = gfx_gpu_create_shader(device, &shader);
    }
    if (!bd->FragmentShader)
    {
        shader.stage = GFX_SHADERSTAGE_FRAGMENT;
        shader.num_uniform_buffers = 0;
        shader.num_samplers = 1;
        shader.code = spirv_fragment;
        shader.code_size = sizeof(spirv_fragment);
        bd->FragmentShader = gfx_gpu_create_shader(device, &shader);
    }
    if (!bd->VertexShader || !bd->FragmentShader)
        return nullptr;

    GfxVertexBufferDescription buffer{};
    buffer.pitch = sizeof(ImDrawVert);
    buffer.input_rate = GFX_VERTEXINPUTRATE_VERTEX;
    GfxVertexAttribute attributes[] = {
        {0, 0, GFX_VERTEXELEMENTFORMAT_FLOAT2, offsetof(ImDrawVert, pos)},
        {1, 0, GFX_VERTEXELEMENTFORMAT_FLOAT2, offsetof(ImDrawVert, uv)},
        {2, 0, GFX_VERTEXELEMENTFORMAT_UBYTE4_NORM, offsetof(ImDrawVert, col)},
    };
    GfxColorTargetDescription target{};
    target.format = format;
    auto& blend = target.blend_state;
    blend.enable_blend = true;
    blend.src_color_blendfactor = GFX_BLENDFACTOR_SRC_ALPHA;
    blend.src_alpha_blendfactor = GFX_BLENDFACTOR_ONE;
    blend.dst_color_blendfactor = blend.dst_alpha_blendfactor = GFX_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
    blend.color_blend_op = blend.alpha_blend_op = GFX_BLENDOP_ADD;

    GfxPipelineInfo pipeline{};
    gfx_pipeline_shaders(&pipeline, bd->VertexShader, bd->FragmentShader);
    pipeline.vertex_input_state.vertex_buffer_descriptions = &buffer;
    pipeline.vertex_input_state.num_vertex_buffers = 1;
    pipeline.vertex_input_state.vertex_attributes = attributes;
    pipeline.vertex_input_state.num_vertex_attributes = 3;
    pipeline.primitive_type = GFX_PRIMITIVETYPE_TRIANGLELIST;
    pipeline.rasterizer_state.fill_mode = GFX_FILLMODE_FILL;
    pipeline.rasterizer_state.cull_mode = GFX_CULLMODE_NONE;
    pipeline.rasterizer_state.front_face = GFX_FRONTFACE_COUNTER_CLOCKWISE;
    pipeline.multisample_state.sample_count = GFX_SAMPLECOUNT_1;
    pipeline.target_info.num_color_targets = 1;
    pipeline.target_info.color_target_descriptions = &target;
    return gfx_gpu_create_pipeline(device, &pipeline);
}

void ImGui_ImplGfx_NewFrame()
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    GfxSamplerCreateInfo sampler{};
    sampler.min_lod = -1000.f;
    sampler.max_lod = 1000.f;
    sampler.address_mode_u = sampler.address_mode_v = sampler.address_mode_w = GFX_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    if (!bd->TexSamplerLinear)
    {
        sampler.min_filter = sampler.mag_filter = GFX_FILTER_LINEAR;
        sampler.mipmap_mode = GFX_SAMPLERMIPMAPMODE_LINEAR;
        bd->TexSamplerLinear = gfx_gpu_create_sampler_info(bd->InitInfo.Device, &sampler);
    }
    if (!bd->TexSamplerNearest)
    {
        sampler.min_filter = sampler.mag_filter = GFX_FILTER_NEAREST;
        sampler.mipmap_mode = GFX_SAMPLERMIPMAPMODE_NEAREST;
        bd->TexSamplerNearest = gfx_gpu_create_sampler_info(bd->InitInfo.Device, &sampler);
    }
    if (!bd->Pipeline)
        bd->Pipeline = ImGui_ImplGfx_CreatePipeline(bd->InitInfo.ColorTargetFormat);
}

static void DestroyTexture(GfxDevice* device, ImTextureData* tex)
{
    if (tex->GetTexID() != ImTextureID_Invalid)
        gfx_gpu_release_texture(device, (GfxTexture*)(intptr_t)tex->GetTexID());
    tex->SetTexID(ImTextureID_Invalid);
    tex->SetStatus(ImTextureStatus_Destroyed);
}

static void UpdateTexture(ImGui_ImplGfx_Data* bd, ImTextureData* tex, GfxCmd* cmd)
{
    auto* device = bd->InitInfo.Device;
    if (tex->Status == ImTextureStatus_WantDestroy && tex->UnusedFrames > 0)
        DestroyTexture(device, tex);
    bool create = tex->Status == ImTextureStatus_WantCreate;
    if (!create && tex->Status != ImTextureStatus_WantUpdates)
        return;
    IM_ASSERT(tex->Format == ImTextureFormat_RGBA32);
    unsigned x = create ? 0 : tex->UpdateRect.x, y = create ? 0 : tex->UpdateRect.y;
    unsigned w = create ? tex->Width : tex->UpdateRect.w, h = create ? tex->Height : tex->UpdateRect.h;
    unsigned pitch = w * tex->BytesPerPixel, size = pitch * h;
    if (size > bd->TexTransferBufferSize)
    {
        GfxTransferInfo info{GFX_TRANSFERBUFFERUSAGE_UPLOAD, size};
        auto* transfer = gfx_gpu_create_transfer(device, &info);
        if (!transfer) return;
        gfx_gpu_release_transfer(device, bd->TexTransferBuffer);
        bd->TexTransferBuffer = transfer;
        bd->TexTransferBufferSize = size;
    }
    auto* dst = static_cast<unsigned char*>(gfx_gpu_map_transfer(device, bd->TexTransferBuffer, true));
    if (!dst) return;
    for (unsigned row = 0; row < h; ++row)
        std::memcpy(dst + row * pitch, tex->GetPixelsAt(x, y + row), pitch);
    gfx_gpu_unmap_transfer(device, bd->TexTransferBuffer);

    auto* texture = (GfxTexture*)(intptr_t)tex->GetTexID();
    if (create)
    {
        IM_ASSERT(tex->GetTexID() == ImTextureID_Invalid && !tex->BackendUserData);
        GfxTextureInfo info{w, h, 1, GFX_TEXTUREUSAGE_SAMPLER};
        texture = gfx_gpu_create_texture(device, &info);
        if (!texture) return;
    }
    GfxTextureUpload upload{bd->TexTransferBuffer, 0, w, h, x, y};
    auto* pass = gfx_gpu_begin_copy(cmd);
    gfx_gpu_upload_texture(pass, &upload, texture, 0);
    gfx_gpu_end_copy(pass);
    tex->SetTexID((ImTextureID)(intptr_t)texture);
    tex->SetStatus(ImTextureStatus_OK);
}

void ImGui_ImplGfx_UpdateTexture(ImTextureData* tex)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    if (tex->Status == ImTextureStatus_WantDestroy) {
        if (tex->UnusedFrames > 0) DestroyTexture(bd->InitInfo.Device, tex);
        return;
    }
    if (auto* cmd = gfx_gpu_acquire_command(bd->InitInfo.Device)) {
        UpdateTexture(bd, tex, cmd);
        gfx_gpu_submit(cmd);
    }
}

static void ReleaseFrameBuffer(GfxDevice* device, ImGui_ImplGfx_FrameBuffer& fb)
{
    gfx_gpu_release_buffer(device, fb.Buffer);
    gfx_gpu_release_transfer(device, fb.Transfer);
    fb = {};
}

static bool GrowBuffer(GfxDevice* device, ImGui_ImplGfx_FrameBuffer& fb, unsigned size, unsigned usage)
{
    if (fb.Size >= size) return true;
    GfxBufferInfo buffer{};
    buffer.size = size;
    buffer.usage = usage | GFX_BUFFERUSAGE_STREAM;
    GfxTransferInfo transfer{GFX_TRANSFERBUFFERUSAGE_UPLOAD, size};
    ImGui_ImplGfx_FrameBuffer next{gfx_gpu_create_buffer(device, &buffer), gfx_gpu_create_transfer(device, &transfer), size};
    if (!next.Buffer || !next.Transfer)
    {
        ReleaseFrameBuffer(device, next);
        return false;
    }
    ReleaseFrameBuffer(device, fb);
    fb = next;
    return true;
}

void ImGui_ImplGfx_PrepareDrawData(ImDrawData* data, GfxCmd* cmd)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    auto* device = bd->InitInfo.Device;
    auto& fd = bd->MainWindowFrameData;
    fd.Ready = false;
    if (int(data->DisplaySize.x * data->FramebufferScale.x + .5f) <= 0 ||
        int(data->DisplaySize.y * data->FramebufferScale.y + .5f) <= 0 || data->TotalVtxCount <= 0)
        return;
    if (data->Textures)
        for (auto* tex : *data->Textures)
            if (tex->Status != ImTextureStatus_OK) UpdateTexture(bd, tex, cmd);

    unsigned vs = data->TotalVtxCount * sizeof(ImDrawVert), is = data->TotalIdxCount * sizeof(ImDrawIdx);
    if (!GrowBuffer(device, fd.Vertices, vs, GFX_BUFFERUSAGE_VERTEX) ||
        !GrowBuffer(device, fd.Indices, is, GFX_BUFFERUSAGE_INDEX)) return;
    auto* vtx = static_cast<ImDrawVert*>(gfx_gpu_map_transfer(device, fd.Vertices.Transfer, true));
    if (!vtx) return;
    auto* idx = static_cast<ImDrawIdx*>(gfx_gpu_map_transfer(device, fd.Indices.Transfer, true));
    if (!idx)
    {
        gfx_gpu_unmap_transfer(device, fd.Vertices.Transfer);
        return;
    }
    for (const auto* list : data->CmdLists)
    {
        std::memcpy(vtx, list->VtxBuffer.Data, list->VtxBuffer.Size * sizeof(*vtx));
        std::memcpy(idx, list->IdxBuffer.Data, list->IdxBuffer.Size * sizeof(*idx));
        vtx += list->VtxBuffer.Size;
        idx += list->IdxBuffer.Size;
    }
    gfx_gpu_unmap_transfer(device, fd.Vertices.Transfer);
    gfx_gpu_unmap_transfer(device, fd.Indices.Transfer);
    auto* pass = gfx_gpu_begin_copy(cmd);
    gfx_gpu_upload_buffer(pass, fd.Vertices.Transfer, fd.Vertices.Buffer, 0, vs, true);
    gfx_gpu_upload_buffer(pass, fd.Indices.Transfer, fd.Indices.Buffer, 0, is, true);
    gfx_gpu_end_copy(pass);
    fd.Ready = true;
}

void ImGui_ImplGfx_SetupRenderState(ImDrawData* data, GfxPipeline* pipeline, GfxCmd* cmd, GfxPass* pass,
                                    ImGui_ImplGfx_FrameData* fd, int width, int height)
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    bd->CurrentSampler = bd->TexSamplerLinear;
    gfx_gpu_bind_pipeline(pass, pipeline);
    if (data->TotalVtxCount > 0)
    {
        auto vb = gfx_buffer_binding(fd->Vertices.Buffer, 0);
        auto ib = gfx_buffer_binding(fd->Indices.Buffer, 0);
        gfx_gpu_bind_vertex_buffers(pass, 0, &vb, 1);
        gfx_gpu_bind_index_buffer(pass, &ib, sizeof(ImDrawIdx) == 4);
    }
    GfxViewport viewport{0, 0, float(width), float(height), 0, 1};
    gfx_gpu_viewport(pass, &viewport);
    float sx = 2.f / data->DisplaySize.x, sy = 2.f / data->DisplaySize.y;
    float projection[] = {sx, sy, -1.f - data->DisplayPos.x * sx, -1.f - data->DisplayPos.y * sy};
    gfx_gpu_push_vertex_uniform(cmd, 0, projection, sizeof(projection));
}

void ImGui_ImplGfx_RenderDrawData(ImDrawData* data, GfxCmd* cmd, GfxPass* pass, GfxPipeline* pipeline)
{
    int w = int(data->DisplaySize.x * data->FramebufferScale.x + .5f);
    int h = int(data->DisplaySize.y * data->FramebufferScale.y + .5f);
    auto* bd = ImGui_ImplGfx_GetBackendData();
    auto& fd = bd->MainWindowFrameData;
    if (!pipeline) pipeline = bd->Pipeline;
    if (w <= 0 || h <= 0 || !pipeline || (data->TotalVtxCount && !fd.Ready)) return;

    auto& platform = ImGui::GetPlatformIO();
    ImGui_ImplGfx_RenderState state{bd->InitInfo.Device};
    platform.Renderer_RenderState = bd->RenderState = &state;
    ImGui_ImplGfx_SetupRenderState(data, pipeline, cmd, pass, &fd, w, h);
    int base_vertex = 0;
    unsigned base_index = 0;
    ImVec2 off = data->DisplayPos, scale = data->FramebufferScale;
    for (const auto* list : data->CmdLists)
    {
        for (const ImDrawCmd& draw : list->CmdBuffer)
        {
            if (draw.UserCallback)
            {
                if (draw.UserCallback == ResetRenderState
#ifdef ImDrawCallback_ResetRenderState
                    || draw.UserCallback == ImDrawCallback_ResetRenderState
#endif
                )
                    ImGui_ImplGfx_SetupRenderState(data, pipeline, cmd, pass, &fd, w, h);
                else
                    draw.UserCallback(list, &draw);
                continue;
            }
            float x = SDL_max(0.f, (draw.ClipRect.x - off.x) * scale.x);
            float y = SDL_max(0.f, (draw.ClipRect.y - off.y) * scale.y);
            float right = SDL_min(float(w), (draw.ClipRect.z - off.x) * scale.x);
            float bottom = SDL_min(float(h), (draw.ClipRect.w - off.y) * scale.y);
            if (right <= x || bottom <= y) continue;
            GfxRect rect{int(x), int(y), int(right - x), int(bottom - y)};
            gfx_gpu_set_scissor(pass, &rect);
            GfxTextureSamplerBinding binding{(GfxTexture*)(intptr_t)draw.GetTexID(), bd->CurrentSampler};
            if (!binding.texture || !binding.sampler) continue;
            gfx_gpu_bind_fragment_samplers(pass, 0, &binding, 1);
            gfx_gpu_draw_indexed(pass, draw.ElemCount, 1, base_index + draw.IdxOffset, base_vertex + int(draw.VtxOffset), 0);
        }
        base_vertex += list->VtxBuffer.Size;
        base_index += list->IdxBuffer.Size;
    }
    GfxRect full{0, 0, w, h};
    gfx_gpu_set_scissor(pass, &full);
    platform.Renderer_RenderState = bd->RenderState = nullptr;
}

void ImGui_ImplGfx_Shutdown()
{
    auto* bd = ImGui_ImplGfx_GetBackendData();
    auto* device = bd->InitInfo.Device;
    auto& platform = ImGui::GetPlatformIO();
    for (auto* tex : platform.Textures)
        if (tex->RefCount == 1) DestroyTexture(device, tex);
    ReleaseFrameBuffer(device, bd->MainWindowFrameData.Vertices);
    ReleaseFrameBuffer(device, bd->MainWindowFrameData.Indices);
    gfx_gpu_release_transfer(device, bd->TexTransferBuffer);
    gfx_gpu_release_pipeline(device, bd->Pipeline);
    gfx_gpu_release_shader(device, bd->VertexShader);
    gfx_gpu_release_shader(device, bd->FragmentShader);
    gfx_gpu_release_sampler(device, bd->TexSamplerLinear);
    gfx_gpu_release_sampler(device, bd->TexSamplerNearest);
    auto& io = ImGui::GetIO();
    io.BackendRendererName = nullptr;
    io.BackendRendererUserData = nullptr;
    io.BackendFlags &= ~(ImGuiBackendFlags_RendererHasTextures | ImGuiBackendFlags_RendererHasVtxOffset);
    platform.ClearRendererHandlers();
    IM_DELETE(bd);
}
