#pragma once
/* Windows x64 C ABI 1. Text is UTF-8. Borrowed pointers are valid during the call only. */
#ifdef __cplusplus
extern "C" {
#endif
enum { SP_LOAD=1, SP_VALIDATE, SP_PRESS, SP_HOLD, SP_STATE, SP_IDLE, SP_UNLOAD, SP_DB_READ, SP_DB_WRITE };
typedef struct StreamPadEvent {
    unsigned abi, size, event, revision;
    int slot, remote;
    const char *action;                 /* local action ID */
    const void *context;
    const char *(*value)(const void *context,const char *field);
    const char *(*snapshot)(const void *context); /* lazy, read-only board JSON */
    int (*post)(const char *json);       /* asynchronous editor command, press/hold only */
    int state;                           /* Toggles: -1 unknown, 0 off, 1 on. SP_DB_READ output / SP_DB_WRITE input: hundredths of a dB. */
    char message[256];                   /* optional success or validation/error details */
} StreamPadEvent;
/* Optional member panel extension. Only access after checking event.size.
   The UTF-8 result belongs to the host and is valid only for this callback. */
enum { SP_PANEL_CAPACITY=65536 };
typedef struct {StreamPadEvent base;char *payload;unsigned capacity;} StreamPadPanelEvent;
typedef int (*StreamPadHandler)(StreamPadEvent *event);
#ifdef _WIN32
#define SP_EXPORT __declspec(dllexport)
#else
#define SP_EXPORT
#endif
#if !defined(SP_HOST)
SP_EXPORT int StreamPadPlugin(StreamPadEvent *event); /* 0 success, nonzero error */
#endif
#ifdef __cplusplus
}
#endif
