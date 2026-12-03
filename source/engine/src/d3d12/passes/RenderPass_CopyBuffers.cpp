/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "xe/Mem.h"
#include "d3d12/Render_D3D12.h"
#include "Render_shared.h"

typedef struct copypass_s {
    render_pass_t super;

} copypass_t;


RENDER_PASS_DEFINE( CopyPass, CopyPass, copypass_t )


/*==========================================================================================================*/
void CopyPass_Initialise(struct render_pass_s* self_) {

}

/*==========================================================================================================*/
void CopyPass_Finalise( struct render_pass_s* self_ ) {

}

/*==========================================================================================================*/
void CopyPass_Render( struct render_pass_s* self_, struct render_pass_s* prevPass, batch_cmd_scene3d_t* scene ) {

}