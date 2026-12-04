%option yylineno
%option never-interactive
%option nounistd

DIGIT       [0-9]
LETTER      [_a-zA-Z]
HEX         [a-fA-F0-9]
BINARY      [0-1]
SCI         [Ee][+-]?{DIGIT}+

%{

/*
==============================================================================================================
    This file is part of XEngine
    Copyright (C) 2026 James Steele. All rights reserved.
==============================================================================================================
*/

#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include "xe/Sys.h"
#include "xe/FS.h"
#include "xe/Md5MeshLoader.h"
#include "Md5MeshParser.h"

#define register
extern md5_model_t * md5LoadModel;

%}

%% 

"/*" {
        int c;

        while((c = yyinput()) != 0 && c != EOF) {
            if(c == '*') {
                if((c = yyinput()) == '/')
                    break;
                else
                    unput(c);
            }
        }
    }

"//"[^\n]*                          { /* Eat up comments */ }
"MD5Version"                        { return KW_VERSION; }
"commandline"                       { return KW_COMMANDLINE; }
"numJoints"                         { return KW_NUMJOINTS; } 
"numMeshes"                         { return KW_NUMMESHES; }
"joints"                            { return KW_JOINTS; }
"mesh"                              { return KW_MESH; }
"name"                              { return KW_NAME; }
"shader"                            { return KW_SHADER; }
"numverts"                          { return KW_NUMVERTS; }
"numtris"                           { return KW_NUMTRIS; }
"numweights"                        { return KW_NUMWEIGHTS; }
"vert"                              { return KW_VERT; }
"weight"                            { return KW_WEIGHT; }
"tri"                               { return KW_TRI; }
"<"                                 { return '<'; }
">"                                 { return '>'; }
"{"                                 { return '{'; }
"}"                                 { return '}'; }
":"                                 { return ':'; }
"="                                 { return '='; }
"["                                 { return '['; }
"]"                                 { return ']'; }
","                                 { return ','; }
"("                                 { return '('; }
")"                                 { return ')'; }


{LETTER}({LETTER}|{DIGIT})*         { return IDENTIFIER; }
[-]?{DIGIT}+                        { return LITERAL_INT; }
\"(\\.|[^\\"])*\"                   { return LITERAL_STRING; }
`([^`]|`{2})*`                      { return LITERAL_STRING; }
[-]?{DIGIT}*"."{DIGIT}+	            { return LITERAL_FLOAT; }
[-]?{DIGIT}+"."{DIGIT}*	            { return LITERAL_FLOAT; }

[ \t\v\r\f]                         { }
.                                   { return TOKEN_ERROR; }
\n                                  { Md5MeshLoader_IncrementLine( md5LoadModel ); }

%%

//==========================================================================================================================================
int yywrap() {
    return 1;
}

#if 0
//==========================================================================================================================================
void * yyalloc (size_t bytes) {
    return engine.memory->Malloc(bytes);
}

//==========================================================================================================================================
void*  yyrealloc (void * ptr, size_t bytes) {
    return engine.memory->Realloc(ptr, bytes);
}

//==========================================================================================================================================
void yyfree (void * ptr) {
    engine.memory->Free(ptr);
}

//==========================================================================================================================================
void * yyalloc (size_t bytes, void * yyscanner) {
    return ti::memory->Malloc(bytes, ti::HEAP_PARSE);
}

//==========================================================================================================================================
void * yyrealloc (void * ptr, size_t bytes, void * yyscanner) {
    return ti::memory->Realloc(ptr, bytes, ti::HEAP_PARSE);
}

//==========================================================================================================================================
void yyfree (void * ptr, void * yyscanner) {
    ti::memory->Free(ptr);
}
#endif