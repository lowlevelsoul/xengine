/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "Render_shared.h"
#include "metal/Render_metal.h"
#include "xe/Sys.h"

typedef struct render_pass_simple3d_s {
    render_pass_t super;
    render_gpu_fence_t* fence;
} render_pass_simple3d_t;

RENDER_PASS_DEFINE( Simple3d, Simple3d, render_pass_simple3d_t )

/*==========================================================================================================*/
void Simple3d_Initialise( struct render_pass_s* self_ ) {
    render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );
    pass->fence = Render_GpuFenceCreate();
}

/*==========================================================================================================*/
void Simple3d_Finalise(struct render_pass_s* self_ ) {
    render_pass_simple3d_t* pass = RenderPass_Get( render_pass_simple3d_t, self_ );
    Render_GpuFenceDestroy( pass->fence );
}

/*==========================================================================================================*/
void Simple3d_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t * scene ) {
}

/*==========================================================================================================*/
void Simple3d_WindowResize( struct render_pass_s* self_, uint32_t width, uint32_t height ) {

}
