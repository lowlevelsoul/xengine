/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "xe/Mem.h"
#include "d3d12/Render_D3D12.h"
#include "Render_shared.h"

typedef struct simple3d_s {
    render_pass_t super;
    ID3D12GraphicsCommandList * commandList;
} simple3d_t;

RENDER_PASS_DEFINE( Simple3d, Simple3d, simple3d_t )

/*==========================================================================================================*/
void Simple3d_Initialise( struct render_pass_s* self_ ) { 

    simple3d_t* pass = RenderPass_Get( simple3d_t, self_ );
    pass->commandList

 
}

/*==========================================================================================================*/
void Simple3d_Finalise( struct render_pass_s* self_ ) { }

/*==========================================================================================================*/
void Simple3d_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t* scene ) { }