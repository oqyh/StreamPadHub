#pragma once

#ifdef __cplusplus
extern "C" {
#endif
enum { SP_LOAD=1, SP_VALIDATE, SP_PRESS, SP_HOLD, SP_STATE, SP_IDLE, SP_UNLOAD, SP_DB_READ, SP_DB_WRITE };
typedef struct StreamPadEvent {
    unsigned abi, size, event, revision;
    int slot, remote;
    const char *action;
    const void *context;
    const char *(*value)(const void *context,const char *field);
    const char *(*snapshot)(const void *context);
    int (*post)(const char *json);
    int state;
    char message[256];
} StreamPadEvent;

enum { SP_PANEL_CAPACITY=65536, SP_VOICE_CAPACITY=16, SP_SPEAKER_LIMIT=9 };
typedef struct {StreamPadEvent base;char *payload;unsigned capacity;} StreamPadPanelEvent;

enum { SP_UI_VERSION=1 };
typedef struct StreamPadUIEvent {
    StreamPadEvent base;
    void *view;
    int (*present)(void *view,const char *id,const char *property,const char *value);
} StreamPadUIEvent;
typedef int (*StreamPadHandler)(StreamPadEvent *event);
#ifdef _WIN32
#define SP_EXPORT __declspec(dllexport)
#else
#define SP_EXPORT
#endif
#if !defined(SP_HOST)
SP_EXPORT int StreamPadPlugin(StreamPadEvent *event);
#endif
#ifdef __cplusplus
}
#endif
