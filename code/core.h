#pragma once
#include <stdio.h>

// TARGET SPECIFICATION
#define PLATFORM_WINDOWS 0
#define PLATFORM_LINUX   1
#define PLATFORM_WEB     2

#if defined(_MSC_VER)
    #define PLATFORM PLATFORM_WINDOWS
    #include <malloc.h>
    #define COBJMACROS
    #define WIN32_LEAN_AND_MEAN
    #include <initguid.h>
    #include <windows.h>
#elif defined(__EMSCRIPTEN__)
    #define PLATFORM PLATFORM_WEB
    #include <SDL3/SDL.h>
    //#include <SDL3/SDL_main.h>
    #include <SDL3/SDL_video.h>
    //#include <SDL_opengles.h>
    #include <GLES3/gl3.h>
    #include <emscripten.h>
#elif defined(__GNUC__)
    #define PLATFORM PLATFORM_LINUX
    #include <unistd.h>
    #include <dlfcn.h>
    #include <alloca.h>
    #include <dirent.h>
#endif

#ifndef PLATFORM
    #error No platform defined. Are you using an unsupported toolchain?
#endif

#define BUILD_DEBUG   0
#define BUILD_RELEASE 1

#ifndef BUILD_TYPE
#define BUILD_TYPE BUILD_DEBUG
#endif

// PRIMITIVE DEFINITIONS
typedef __UINT8_TYPE__  u8;
typedef __UINT16_TYPE__ u16;
typedef __UINT32_TYPE__ u32;
typedef __UINT64_TYPE__ u64;
typedef __INT8_TYPE__   i8;
typedef __INT16_TYPE__  i16;
typedef __INT32_TYPE__  i32;
typedef __INT64_TYPE__  i64;
typedef float           f32;
typedef double          f64;
typedef u64             usize;

// SIZE HELPERS
#define SIZE_KB 1000
#define SIZE_MB 1000000
#define SIZE_GB 1000000000

// ASSERTIONS
#define STATIC_ASSERT(condition, msg) typedef char static_assert_##msg[(condition) ? 1 : -1]
//#define ASSERT(condition, msg) do { if(!(condition)) { log(LOG_ERROR, buffer_print("ASSERTION FAILED: %s\n", buffer_print(msg, __VA_ARGS__))); exit(1); } } while(0)
#define ASSERT(condition, msg) do { if(!(condition)) { printf("PRIMITIVE ASSERTION FAILED: %s\n", msg); exit(1); }} while(0)

// /////////////////////////////////////////////////////////
// Core Types: Files, Buffers, Streams

// FILE HANDLE
#if PLATFORM == PLATFORM_WINDOWS
typedef HANDLE FileHandle;
#elif PLATFORM == PLATFORM_LINUX
typedef FILE*  FileHandle;
#elif PLATFORM == PLATFORM_WEB
typedef FILE*  FileHandle;
#endif

// BUFFER
#ifndef BUFFER_POOL_ITEMS_MAX
    #define BUFFER_POOL_ITEMS_MAX 256
#endif

#define buffer_bump_type(pointer_to_buffer, type) (type*)buffer_bump(pointer_to_buffer, sizeof(type))
#define buffer_bump_type_data(pointer_to_buffer, bytes, type) (type*)buffer_bump_data(pointer_to_buffer, (u8*)bytes, sizeof(type))
#define buffer_bump_array(pointer_to_buffer, type, len) (type*)buffer_bump(pointer_to_buffer, sizeof(type) * len)

// Memory buffer with bounds checking and a tracked head for
// bump allocating and string handling.
typedef struct {
    union {
        u8*   bytes;
        char* chars;
    };
    usize size;
    usize head;
    u8    type;
} Buffer;

Buffer buffer_map(u8* memory, usize size);
Buffer buffer_slice(Buffer parent, usize from, usize to);
Buffer buffer_string(const char* string);
u8*    buffer_bump(Buffer* buffer, usize size);
Buffer buffer_bump_buffer(Buffer* parent, usize size);
// Bumps a buffer, but keeps head at the same position, for
// instance, to pass a scratch buffer as function argument.
Buffer buffer_bump_scratch(Buffer* parent, usize size);
void   buffer_reset_head(Buffer* buffer);

void   buffer_write(Buffer* buffer, usize at, u8* bytes, usize size);
void   buffer_append(Buffer* buffer, u8* bytes, usize size);
void   buffer_fill(Buffer* buffer, u8* bytes, usize stride);
void   buffer_concatenate(Buffer* dst, Buffer* src);
void   buffer_print(Buffer* buffer, const char* fmt, ... );

// STREAM
typedef enum {
    STREAM_TYPE_FILE,
    STREAM_TYPE_BUFFER
} StreamType;

typedef enum {
    STREAM_MODE_READ,
    STREAM_MODE_WRITE,
    STREAM_MODE_APPEND
} StreamMode;

typedef struct {
    u8 type;
    u8 mode;
    union {
        FileHandle file;
        struct {
            Buffer* buffer;
            usize   read_head;
        };
    };
} Stream;

Stream stream_from_buffer(Buffer* buffer);
Stream stream_from_file(FileHandle handle);
Stream stream_from_filename(Buffer filename);

u64    stream_size(Stream* stream);
void   stream_track_from_start(Stream* stream, u64 offset);
void   stream_track_from_head(Stream* stream, u64 offset);
void   stream_track_from_end(Stream* stream, u64 offset);

void   stream_read(Buffer* buffer, Stream* stream, usize bytes);
void   stream_read_all(Buffer* buffer, Stream* stream);
void   stream_read_raw(void* mem, Stream* stream, usize bytes);
void   stream_read_all_raw(void* buffer, Stream* stream);

void   stream_write(Stream* stream, u8* bytes, usize size);
void   stream_print(Stream* buffer, const char* fmt, ... );

// /////////////////////////////////////////////////////////
// Logging
// 
// The logger gets 64 layers activated with a u64 mask, the
// first 32 bits reserved for the platform and the last 32
// reserved for the game. There is another u64 bitmask for
// log targets, with 1 << 0 reserved for stdout and 1 << 1
// reserved for stderr. The rest are defined by the game
// layer.
// 
// Log targets are all Stream types, so the user can define
// targets for a number of different file outputs, for
// instance, or a buffer output read by a debug overlay.
// Logs don't need to be outputted as text, either, and can
// instead be arbitrary binary data.

#define LOG_SINKS_MAX 64

typedef struct {
    Buffer name;
    Stream stream;
} LogSink;

typedef struct {
    u64     layer_mask;
    u64     sink_mask;
    LogSink sinks[LOG_SINKS_MAX];
} LogList;

LogList global_log_list = {};

// Initializes the 
void log_print(u64 layers, Buffer buffer);
void log_init();
void log_push_sink(Buffer name, Stream stream, u64 layers);
void log_rebind_sink_layers(u64 sinks, u64 layers);

// /////////////////////////////////////////////////////////
// Timing and Profiling
// TODO: Profiling

u64 time_nanoseconds();

// /////////////////////////////////////////////////////////
// Linear Algebra and Other Maths
// TODO: Vector math, interpolators, other helpers, random

typedef struct {
	union {
		struct { f32 x; f32 y; };
		f32 components[2];
	};
} v2;

typedef struct {
	union {
		struct { f32 x; f32 y; f32 z; };
		struct { f32 r; f32 g; f32 b; };
		f32 components[3];
	};
} v3;

typedef struct {
	union {
		struct { f32 x; f32 y; f32 z; f32 w; };
		struct { f32 r; f32 g; f32 b; f32 a; };
		f32 components[4];
	};
} v4;

typedef struct {
    union {
        struct { f32 x; f32 y; f32 w; f32 h; };
        v4 vector;
    };
} Rect;

typedef struct {
	union {
		struct { i32 x; i32 y; };
		i32 components[2];
	};
} iv2;

typedef struct {
	union {
		struct { i32 x; i32 y; i32 z; i32 w; };
		i32 components[4];
	};
} iv4;

typedef struct {
	union {
		struct { i32 x; i32 y; i32 z; };
		i32 components[3];
	};
} iv3;

v2  v2_new(f32 x, f32 y);
v2  v2_from_iv2(iv2 v);
v3  v3_new(f32 x, f32 y, f32 z);
v4  v4_new(f32 x, f32 y, f32 z, f32 w);
iv3 iv3_new(i32 x, i32 y, i32 z);

// /////////////////////////////////////////////////////////
// Platform Windows and Event Handling
// TODO: Win32, Xlib (xcb now for Vulkan?), and Emscripten
 
typedef struct {
#if PLATFORM == PLATFORM_WINDOWS
    HINSTANCE hInstance;
    HINSTANCE hPrevInstance;
    LPSTR     lpCmdLine;
    int       nCmdShow;
#else
    u8 dummy;
#endif
} ProgramEntryContext;

typedef enum {
    KEYCODE_NONE,
    KEYCODE_W,
    KEYCODE_A,
    KEYCODE_S,
    KEYCODE_D,
    KEYCODE_ESCAPE,
    KEYCODE_COUNT
} Keycode;

typedef enum {
    WINDOW_NO_EVENT,
    WINDOW_KEY_DOWN,
    WINDOW_KEY_UP,
    WINDOW_DEFOCUS,
} WindowEventType;

typedef struct {
    WindowEventType type;
    union {
        Keycode keycode;
    };
} WindowEvent;

typedef struct {
#if PLATFORM == PLATFORM_WINDOWS
    HANDLE handle;
#elif PLATFORM == PLATFORM_LINUX
    xcb_window_t handle;
#elif PLATFORM == PLATFORM_WEB
    SDL_Window*   window;
    SDL_GLContext gl;
#endif
    iv2  size_pixels;
    bool exit_requested;
} Window;

void window_init(Window* window, ProgramEntryContext entry_context, Buffer* scratch);
void window_pump_all_events(Window* window, WindowEvent** events, i32* events_len, Buffer* scratch);
void window_swap_buffers(Window* window);

// /////////////////////////////////////////////////////////
// Dynamic Library Handling
// TODO: OS primitives for dynamic library loading,
// updating, etc.

typedef struct {
    void*  handle;
    Buffer path;
    u64    last_modified;
} DynamicLibrary;

void  dynamic_library_init(DynamicLibrary* lib, Buffer path);
bool  dynamic_library_update(DynamicLibrary* lib);
void* dynamic_library_load_function(DynamicLibrary lib, Buffer name);

// /////////////////////////////////////////////////////////
// Threading and Task System

// /////////////////////////////////////////////////////////
// Platform Audio Device Handling
// TODO: ALSA, WASAPI, and Emscripten

typedef struct {
    // TODO: platform specifics
} AudioDevice;

void audio_device_init(AudioDevice* device, ProgramEntryContext entry_context, Buffer* scratch);
i32  audio_device_frame_count(AudioDevice* device);
void audio_device_write_frames(AudioDevice* device, f32* frames, i32 frames_len);

// /////////////////////////////////////////////////////////
// Vulkan Graphics API
// TODO: Vulkan inspired by No Graphics API.
 
// /////////////////////////////////////////////////////////
// Input System

// /////////////////////////////////////////////////////////
// User Interface Layout

// /////////////////////////////////////////////////////////
// File Format Processing

// /////////////////////////////////////////////////////////
// Runtime Asset Formats
// 
// NOTE: I think we don't have this section, runtime asset
// formats will just be data defined relative to a section
// of code. For instance, GpuTexture will have a format it
// wants, and a helper function which converts a file spec
// into that format.

#ifdef HANDRAIL_IMPLEMENTATION

// BUFFER

Buffer buffer_map(u8* memory, usize size) {
    Buffer buffer = {};
    buffer.bytes = memory;
    buffer.size = size;
    return buffer;
}

Buffer buffer_slice(Buffer parent, usize from, usize to) {
    ASSERT(false, "Not implemented.");
}

Buffer buffer_string(const char* string) {
    Buffer buffer = buffer_map((u8*)string, strlen(string));
    buffer.head = buffer.size;
    return buffer;
}

u8* buffer_bump(Buffer* buffer, usize size) {
    u8* ptr = &buffer->bytes[buffer->head];
    buffer->head += size;
    return ptr;
}

u8* buffer_bump_data(Buffer* buffer, u8* bytes, usize size) {
    u8* ptr = buffer_bump(buffer, size);
    buffer_write(buffer, buffer->head - size, bytes, size);
    return ptr;
}

Buffer buffer_bump_buffer(Buffer* parent, usize size) {
    Buffer child = {};
    child.bytes = buffer_bump(parent, size);
    child.size = size;
    return child;
}

Buffer buffer_bump_scratch(Buffer* parent, usize size) {
    Buffer child = buffer_bump_buffer(parent, size);
    parent->head -= size;
    return child;
}

void buffer_reset_head(Buffer* buffer) {
    buffer->head = 0;
}

void buffer_write(Buffer* buffer, usize at, u8* bytes, usize size) {
    ASSERT(buffer->size > at + size, "Buffer overflow.");
    // LIBC
    memcpy(&buffer->bytes[at], bytes, size);
}

void buffer_append(Buffer* buffer, u8* bytes, usize size) {
    buffer_write(buffer, buffer->head, bytes, size);
}

void buffer_fill(Buffer* buffer, u8* bytes, usize stride) {
    ASSERT(false, "Not implemented");
    // TODO: implement
}

void buffer_concatenate(Buffer* dst, Buffer* src) {
    // TODO: implement
}

void buffer_print(Buffer* buffer, const char* fmt, ... ) {
    // TODO: implement
}

// STREAM

Stream stream_from_buffer(Buffer* buffer) {
    // TODO: implement
    return (Stream){};
}

Stream stream_from_file(FileHandle handle) {
    // TODO: implement
    return (Stream){};
}

Stream stream_from_filename(Buffer filename) {
    // TODO: implement
    return (Stream){};
}

u64 stream_size(Stream* stream) {
    // TODO: implement
    return 0;
}

void stream_track_from_start(Stream* stream, u64 offset) {
    // TODO: implement
}

void stream_track_from_head(Stream* stream, u64 offset) {
    // TODO: implement
}

void stream_track_from_end(Stream* stream, u64 offset) {
    // TODO: implement
}

void stream_read(Buffer* buffer, Stream* stream, usize bytes) {
    // TODO: implement
}

void stream_read_all(Buffer* buffer, Stream* stream) {
    // TODO: implement
}

void stream_read_raw(void* mem, Stream* stream, usize bytes) {
    // TODO: implement
}

void stream_read_all_raw(void* buffer, Stream* stream) {
    // TODO: implement
}

void stream_write(Stream* stream, u8* bytes, usize size) {
    // TODO: implement
}

void stream_print(Stream* buffer, const char* fmt, ... ) {
    // TODO: implement
}

// LOG

void log_print(u64 layers, Buffer buffer) {
    // TODO: implement
}

void log_init() {
    // TODO: implement
}

void log_push_sink(Buffer name, Stream stream, u64 layers) {
    // TODO: implement
}

void log_rebind_sink_layers(u64 sinks, u64 layers) {
    // TODO: implement
}

// MATH
 
v2 v2_new(f32 x, f32 y) {
    return (v2){{ .x = x, .y = y }};
}

v3 v3_new(f32 x, f32 y, f32 z) {
    return (v3){{ .x = x, .y = y, .z = z }};
}

v2 v2_from_iv2(iv2 v) {
    return (v2){{ .x = v.x, .y = v.y }};
}

v4 v4_new(f32 x, f32 y, f32 z, f32 w) {
    return (v4){{ .x = x, .y = y, .z = z, .w = w }};
}

iv3 iv3_new(i32 x, i32 y, i32 z) {
    return (iv3){{ .x = x, .y = y, .z = z }};
}

// PROFILING AND TIME

u64 time_nanoseconds() {
#if PLATFORM == PLATFORM_WEB
    return SDL_GetTicks();
#endif
}

// WINDOW

#if PLATFORM == PLATFORM_WEB
static void
_set_SDL_Attribute(SDL_GLAttr attr, i32 value, const char *attrName)
#define set_SDL_Attribute(x, v) _set_SDL_Attribute(x, v, #x)
{
    if (SDL_GL_SetAttribute(attr, value) == false) {
        printf("SDL set attrib failed: %s, %s\n", attrName, SDL_GetError());
        exit(1);
    }
}
#endif

void window_init(Window* window, ProgramEntryContext entry_context, Buffer* scratch) {
    // TODO: maybe just SDL for all platforms?
#if PLATFORM == PLATFORM_WEB
    //window->window = SDL_CreateWindow("Emscripten", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 360, 360, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_Init(SDL_INIT_VIDEO);
    window->window = SDL_CreateWindow("Emscripten", 360, 360, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    ASSERT(window->window != NULL, "Could not create SDL window.");
    set_SDL_Attribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
    set_SDL_Attribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
    set_SDL_Attribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    set_SDL_Attribute(SDL_GL_DOUBLEBUFFER, 1);
    SDL_SetHint(SDL_HINT_EMSCRIPTEN_KEYBOARD_ELEMENT, "#canvas");
    window->gl = SDL_GL_CreateContext(window->window);
    ASSERT(window->gl != NULL, "Could not great SDL OpenGL context.");
#endif
}

void window_pump_all_events(Window* window, WindowEvent** events, i32* events_len, Buffer* scratch) {
#if PLATFORM == PLATFORM_WEB
    *events = (WindowEvent*)&scratch->bytes[scratch->head];
    *events_len = 0;
    SDL_Event event;
    while(SDL_PollEvent(&event)) {
        WindowEvent win_event = {};
        switch(event.type) {
            case SDL_EVENT_QUIT: {
                window->exit_requested = true;
            } break;
            case SDL_EVENT_KEY_DOWN: {
                win_event.type = WINDOW_KEY_DOWN;
                switch(event.key.scancode) {
                    case SDL_SCANCODE_W:      { win_event.keycode = KEYCODE_W; break; }
                    case SDL_SCANCODE_A:      { win_event.keycode = KEYCODE_A; break; }
                    case SDL_SCANCODE_S:      { win_event.keycode = KEYCODE_S; break; }
                    case SDL_SCANCODE_D:      { win_event.keycode = KEYCODE_D; break; }
                    case SDL_SCANCODE_ESCAPE: { win_event.keycode = KEYCODE_ESCAPE; break; }
                    default: { win_event.type = WINDOW_NO_EVENT; break; }
                };
            } break;
            case SDL_EVENT_KEY_UP: {
                win_event.type = WINDOW_KEY_UP;
                switch(event.key.scancode) {
                    case SDL_SCANCODE_W:      { win_event.keycode = KEYCODE_W; break; }
                    case SDL_SCANCODE_A:      { win_event.keycode = KEYCODE_A; break; }
                    case SDL_SCANCODE_S:      { win_event.keycode = KEYCODE_S; break; }
                    case SDL_SCANCODE_D:      { win_event.keycode = KEYCODE_D; break; }
                    case SDL_SCANCODE_ESCAPE: { win_event.keycode = KEYCODE_ESCAPE; break; }
                    default: { win_event.type = WINDOW_NO_EVENT; break; }
                };
            } break;
            case SDL_EVENT_WINDOW_FOCUS_LOST: 
            case SDL_EVENT_WINDOW_MINIMIZED:
                win_event.type = WINDOW_DEFOCUS;
                break;
            case SDL_EVENT_WINDOW_RESIZED: {
                window->size_pixels.x = event.window.data1;
                window->size_pixels.y = event.window.data2;
            } break;
            case SDL_EVENT_MOUSE_BUTTON_DOWN: {
            } break;
            default: break;
        }
        if(win_event.type != WINDOW_NO_EVENT) {
            buffer_bump_type_data(scratch, &win_event, WindowEvent);
            *events_len += 1;
        }
    }
    SDL_GetWindowSize(window->window, &window->size_pixels.x, &window->size_pixels.y);
#endif
}

void window_swap_buffers(Window* window) {
#if PLATFORM == PLATFORM_WEB
	SDL_GL_SwapWindow(window->window);
#endif
}

// DYNAMIC LIBRARY

void dynamic_library_init(DynamicLibrary* lib, Buffer path) {
    // TODO: implement
}

bool dynamic_library_update(DynamicLibrary* lib) {
    // TODO: implement
    return false;
}

void* dynamic_library_load_function(DynamicLibrary lib, Buffer name) {
    // TODO: implement
    return NULL;
}

// AUDIO DEVICE

void audio_device_init(AudioDevice* device, ProgramEntryContext entry_context, Buffer* scratch) {
    // TODO: implement
}

i32 audio_device_frame_count(AudioDevice* device) {
    // TODO: implement
    return 0;
}

void audio_device_write_frames(AudioDevice* device, f32* frames, i32 frames_len) {
    // TODO: implement
}


#endif
