/*
  Simple DirectMedia Layer
  Copyright (C) 2018-2019 Ash Logan <ash@heyquark.com>
  Copyright (C) 2018-2019 Roberto Van Eeden <r.r.qwertyuiop.r.r@gmail.com>
  Copyright (C) 2022 GaryOderNichts <garyodernichts@gmail.com>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include "../../SDL_internal.h"

#if SDL_VIDEO_RENDER_WIIU

#include "SDL_hints.h"
#include "../SDL_sysrender.h"
#include "SDL_render_wiiu.h"

#include <whb/gfx.h>
#include <gx2/registers.h>
#include <gx2/state.h>
#include <gx2/draw.h>
#include <gx2/swap.h>
#include <gx2/display.h>
#include <gx2r/buffer.h>
#include <gx2r/draw.h>

int WIIU_SDL_SetVSync(SDL_Renderer * renderer, const int vsync)
{
    GX2SetSwapInterval(vsync ? 1 : 0);

    if (GX2GetSwapInterval() > 0) {
        renderer->info.flags |= SDL_RENDERER_PRESENTVSYNC;
    } else {
        renderer->info.flags &= ~SDL_RENDERER_PRESENTVSYNC;
    }
    return 0;
}

void WIIU_SDL_RenderPresent(SDL_Renderer * renderer)
{
    WIIU_RenderData *data = (WIIU_RenderData *) renderer->driverdata;
    WIIU_TextureData *tdata = (WIIU_TextureData *) data->windowTex.driverdata;
    Uint32 flags = SDL_GetWindowFlags(renderer->window);
    /* With a GamePad-only window owning the GamePad (SDL_HINT_WIIU_DRC_WINDOW), the other windows are the TV's
       alone and leave the swap to it: it is presented after them */
    SDL_bool drcOwned = SDL_GetHintBoolean(SDL_HINT_WIIU_DRC_WINDOW, SDL_FALSE);
    SDL_bool drcWindow = (flags & SDL_WINDOW_WIIU_GAMEPAD_ONLY) ? SDL_TRUE : SDL_FALSE;

    /* Make sure rendering is finished so that we don't see an incomplete image. */
    GX2DrawDone();

    /* Only render to TV if the window is *not* drc-only */
    if (!(flags & SDL_WINDOW_WIIU_GAMEPAD_ONLY)) {
        GX2CopyColorBufferToScanBuffer(&tdata->main_plane.cbuf, GX2_SCAN_TARGET_TV);
    }

    if (!(flags & SDL_WINDOW_WIIU_TV_ONLY) && (drcWindow || !drcOwned)) {
        GX2CopyColorBufferToScanBuffer(&tdata->main_plane.cbuf, GX2_SCAN_TARGET_DRC);
    }

    /* Swap buffers */
    if (drcWindow || !drcOwned) {
        GX2SwapScanBuffers();
    }
    GX2Flush();

    /* Restore SDL context state */
    GX2SetContextState(data->ctx);

    /* TV and DRC can now be enabled after the first frame was drawn */
    GX2SetTVEnable(TRUE);
    GX2SetDRCEnable(TRUE);

    /* Free the list of render and draw data */
    WIIU_FreeRenderData(data);
    WIIU_TextureDoneRendering(data);
}

#endif /* SDL_VIDEO_RENDER_WIIU */
