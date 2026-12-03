/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#ifndef __MD5MESHLOADER_H__
#define __MD5MESHLOADER_H__

#include "xe/Platform.h"

typedef struct render_model_s render_model_t;

bool Mesh_Load( render_model_t *model, const char *filename );

#endif // MD5MESHLOADER_H