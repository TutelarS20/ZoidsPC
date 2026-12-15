#include "imgui_impl_gfx.h"

void imgui_setup_additive(ImDrawData *data, GfxPipeline *pipeline,
                          GfxCmd *cmd, GfxPass *pass)
{
    auto *bd = ImGui_ImplGfx_GetBackendData();
    auto *sampler = bd->CurrentSampler; // May be a GX picture sampler.
    ImGui_ImplGfx_SetupRenderState(data, pipeline, cmd, pass, &bd->MainWindowFrameData,
        (int)(data->DisplaySize.x * data->FramebufferScale.x + .5f),
        (int)(data->DisplaySize.y * data->FramebufferScale.y + .5f));
    bd->CurrentSampler = sampler;
}

void imgui_picture_sampler(const ImDrawList *, const ImDrawCmd *cmd)
{
    ImGui_ImplGfx_GetBackendData()->CurrentSampler =
        static_cast<GfxSampler *>(cmd->UserCallbackData);
}
