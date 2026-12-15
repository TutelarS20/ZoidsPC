#include "types.h"
#include "cobj.h"
void net_full_view(void *camera)
{
    HSD_RectS16 viewport = {0, 640, 0, 480};
    Scissor scissor = {0, 640, 0, 480};
    HSD_CObjSetViewport(camera, &viewport);
    HSD_CObjSetScissor(camera, &scissor);
    HSD_CObjSetAspect(camera, 4.f/3.f);
}
