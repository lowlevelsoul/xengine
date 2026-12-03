/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include "xe/GameInterface.h"
#include "xe/Render.h"
#include "xe/RenderBatch.h"
#include "xe/Mem.h"

static void Game_Initialise( void );
static void Game_Finalise( void );
static void Game_Think( void );
static const char * Game_GetTitle( void );

typedef struct game_s {
    render_model_t model;
    mat4_t transform;
    render_batch_t * renderBatch;
    float angle;
} game_t;

game_t game;


static void Game_Draw(void);

/*==========================================================================================================*/
void Game_Publish( game_interface_t *gameInterface ) {
    gameInterface->GameInitialise = Game_Initialise;
    gameInterface->GameFinalise = Game_Finalise;
    gameInterface->GameThink = Game_Think;
    gameInterface->GameGetTitle = Game_GetTitle;
}

/*==========================================================================================================*/
static void Game_Initialise( void ) {
    Mem_Zero( &game, sizeof( game ) );
    game.renderBatch = RB_Create( 1024 * 1024 * 8 );
    
    RenderModel_CreateCube( &game.model, 2, 2, 2 );
    
    game.angle = 0;
}

/*==========================================================================================================*/
static void Game_Finalise( void ) {
}

/*==========================================================================================================*/
static void Game_Think( void ) {
    game.angle += 90.0f * 0.016f;
    while ( game.angle > 360.0f ) {
        game.angle -= 360.0f;
    }
    
    Game_Draw();
}

/*==========================================================================================================*/
void Game_Draw(void) {
    uint32_t w, h;
    render_window_t * rw = Render_GetWindow();
    RenderWindow_GetSizeScaled( rw, &w, &h );
    
    float aspect = ( float ) w / ( float ) h;
    
    mat4_t projMat;
    Mat4_SetPerspectiveLH( &projMat, Scalar_DegToRad( 80.0f ), aspect, 1, 500 );
    
    mat4_t viewMat;
    vec3_t eye = { 0, 2, -6 };
    vec3_t target = { 0, 0, 0 };
    vec3_t up = { 0, 1, 0 };
    Mat4_SetLookAtLH( &viewMat, &eye, &target, &up );
    
    float vp[] = { 0, 0, (float) w-1, (float) h-1};
    
    vec3_t lightDir = { -2, -6, 3};
    vec3_t lightColour = {1, 1, 1};
    vec3_t lightAmbient = { .3f, .3f, .3f };
    
    mat4_t transform;
    Mat4_SetIdentity( &transform );
    vec3_t axis = {0, 1, 0};
    Mat4_SetRotationAA( &transform, &axis, Scalar_DegToRad( game.angle) );

    
    batch_cmd_scene_t  * cmdScene = RB_BeginScene( game.renderBatch );
    {
        RB_BeginScene3d( game.renderBatch, &viewMat, &projMat, vp);
        {
            RB_SetGlobalLight( game.renderBatch, &lightDir, &lightColour, &lightAmbient );
            RB_SubmitModel( game.renderBatch, &game.model, &transform );
        }
        RB_EndScene3d( game.renderBatch );
    }
    RB_EndScene( game.renderBatch );
    
    Render_SubmitScene( cmdScene );
}

/*==========================================================================================================*/
static const char * Game_GetTitle( void ) {
    return "Infestation";
}
