#pragma once
#include <stdio.h>
#include <math.h>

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
		struct { i32 x; i32 y; i32 z; };
		i32 components[3];
	};
} iv3;

typedef struct {
	union {
		struct { i32 x; i32 y; i32 z; i32 w; };
		i32 components[4];
	};
} iv4;

static inline bool within_epsilon(f32 a, f32 b, f32 e);
static inline i32  true_mod(i32 a, i32 b);
static inline f32  radians(f32 degrees);

static inline f32  min(f32 a, f32 b);
static inline f32  max(f32 a, f32 b);
static inline f32  clamp(f32 v, f32 min, f32 max);
static inline f32  move_to_zero(f32 value, f32 amount);
static inline f32  lerp(f32 a, f32 b, f32 t);
static inline f32  smoothstep(f32 n);
static inline f32  smootherstep(f32 n);

static inline v2   v2_new(f32 x, f32 y);
static inline v2   v2_zero();
static inline v2   v2_identity();
static inline v2   v2_from_iv2(iv2 v);
static inline void v2_copy(f32* dst, v2 v);
static inline v2   v2_normalize(v2 v);
static inline v2   v2_scale(v2 v, f32 s);
static inline v2   v2_add(v2 a, v2 b);
static inline v2   v2_sub(v2 a, v2 b);
static inline v2   v2_mult(v2 a, v2 b);
static inline v2   v2_div(v2 a, v2 b);
static inline v2   v2_abs(v2 a);
static inline v2   v2_min(v2 a, v2 b);
static inline v2   v2_max(v2 a, v2 b);
static inline v2   v2_lerp(v2 a, v2 b, f32 t);
static inline f32  v2_distance_squared(v2 a, v2 b);
static inline f32  v2_distance(v2 a, v2 b);
static inline f32  v2_dot(v2 a, v2 b);
static inline f32  v2_cross(v2 a, v2 b);

static inline v3   v3_new(f32 x, f32 y, f32 z);
static inline v3   v3_zero();
static inline v3   v3_fill(f32 v);
static inline v3   v3_identity();
static inline void v3_copy(f32* dst, v3 v);
static inline v3   v3_add(v3 a, v3 b);
static inline v3   v3_sub(v3 a, v3 b);
static inline f32  v3_magnitude(v3 v);
static inline v3   v3_scale(v3 v, f32 s);
static inline v3   v3_normalize(v3 v);
static inline v3   v3_cross(v3 a, v3 b);
static inline v3   v3_lerp(v3 a, v3 b, f32 t);
static inline f32  v3_distance_squared(v3 a, v3 b);
static inline f32  v3_distance(v3 a, v3 b);
static inline f32  v3_dot(v3 a, v3 b);

static inline v4   v4_new(f32 x, f32 y, f32 z, f32 w);
static inline v4   v4_zero();
static inline v4   v4_identity();
static inline v4   v4_lerp(v4 a, v4 b, f32 t);
static inline void v4_copy(f32* dst, v4 v);

static inline iv2  iv2_new(i32 x, i32 y);
static inline bool iv2_eq(iv2 a, iv2 b);
static inline iv2  iv2_scale(iv2 v, i32 scale);
static inline iv2  iv2_add(iv2 a, iv2 b);
static inline iv2  iv2_sub(iv2 a, iv2 b);
static inline f32  iv2_distance(iv2 a, iv2 b);

static inline iv3  iv3_new(i32 x, i32 y, i32 z);

// Matrices are column major
// TODO: Rename res to dst and move to front in all cases.
void               m4_identity(f32* res);
void               m4_perspective(f32 fovy, f32 aspect, f32 zfar, f32 znear, f32* res);
void               m4_lookat(v3 origin, v3 target, v3 up, f32* res);
void               m4_mul(f32* a, f32* b, f32* res);
static inline void m4_translation(v3 v, f32* res);
void               m4_scale(v3 v, f32* res);
void               m4_rotation(f32 x, f32 y, f32 z, f32* res);
void               m4_from_quat(f32* q, f32* res);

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
    WINDOW_MOUSE_MOTION,
    WINDOW_DEFOCUS,
} WindowEventType;

typedef struct {
    WindowEventType type;
    union {
        Keycode keycode;
        v2      mouse_position;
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

static inline bool within_epsilon(f32 a, f32 b, f32 e) {
    return (fabs(a - b) <= e);
}

static inline i32 true_mod(i32 a, i32 b) {
    return ((a % b) + b) % b;
}

static inline f32 radians(f32 degrees) {
	return degrees * 0.0174533;
}

static inline f32 min(f32 a, f32 b) {
	if(a > b) return b;
	return a;
}

static inline f32 max(f32 a, f32 b) {
	if(a < b) return b;
	return a;
}

static inline f32 clamp(f32 v, f32 min, f32 max) {
	if(v < min) return min;
	if(v > max) return max;
	return v;
}

static inline f32 move_to_zero(f32 value, f32 amount) {
	if(value > 0.0f) {
		value -= amount;
		if(value < 0.0f) value = 0.0f;
	}
	if(value < 0.0f) {
		value += amount;
		if(value > 0.0f) value = 0.0f;
	}
	return value;
}

f32 lerp(f32 a, f32 b, f32 t) {
	return (1.0f - t) * a + t * b;
}

static inline f32 smoothstep(f32 n) {
    return n * n * (3.0 - 2.0 * n);
}

static inline f32 smootherstep(f32 n) {
    return n * n / (2.0 * n * n - 2.0 * n + 1.0);
}

static inline v2 v2_new(f32 x, f32 y) {
    return (v2){{{ x, y }}};
}

static inline v2 v2_zero() {
	return v2_new(0.0f, 0.0f);
}

static inline v2 v2_identity() {
	return v2_new(1.0f, 1.0f);
}

static inline v2 v2_from_iv2(iv2 v) {
	return v2_new(v.x, v.y);
}

static inline void v2_copy(f32* dst, v2 v) {
	dst[0] = v.x;
	dst[1] = v.y;
}

static inline f32 v2_magnitude(v2 v) {
	return sqrt(v.x * v.x + v.y * v.y);
}

static inline v2 v2_scale(v2 v, f32 s) {
	return v2_new(v.x * s, v.y * s);
}

static inline v2 v2_normalize(v2 v) {
	f32 mag = v2_magnitude(v);
	if(mag == 0.0f) {
		return v2_zero();
	}
	return v2_new(v.x / mag, v.y / mag);
}

static inline v2 v2_add(v2 a, v2 b) {
	return v2_new(a.x + b.x, a.y + b.y);
}

static inline v2 v2_sub(v2 a, v2 b) {
	return v2_new(a.x - b.x, a.y - b.y);
}

static inline v2 v2_mult(v2 a, v2 b) {
	return v2_new(a.x * b.x, a.y * b.y);
}

static inline v2 v2_div(v2 a, v2 b) {
	return v2_new(a.x / b.x, a.y / b.y);
}

static inline v2 v2_fabs(v2 a) {
	return v2_new(fabs(a.x), fabs(a.y));
}

static inline v2 v2_min(v2 a, v2 b) {
	return v2_new(min(a.x, b.x), min(a.y, b.y));
}

static inline v2 v2_max(v2 a, v2 b) {
	return v2_new(max(a.x, b.x), max(a.y, b.y));
}

static inline v2 v2_lerp(v2 a, v2 b, f32 t) {
	return v2_new(lerp(a.x, b.x, t), lerp(a.y, b.y, t));
}

static inline f32 v2_distance_squared(v2 a, v2 b) {
	f32 dx = a.x - b.x;
	f32 dy = a.y - b.y;
	return dx * dx + dy * dy;
}

static inline f32 v2_distance(v2 a, v2 b) {
	return sqrt(v2_distance_squared(a, b));
}

static inline f32 v2_dot(v2 a, v2 b) {
	return a.x * b.x + a.y * b.y;
}

static inline f32 v2_cross(v2 a, v2 b) {
	return a.x * b.y - a.y * b.x;
}

static inline iv2 iv2_new(i32 x, i32 y) {
	return (iv2){{{ x, y }}};
}

static inline bool iv2_eq(iv2 a, iv2 b) {
	return a.x == b.x && a.y == b.y;
}

static inline iv2 iv2_scale(iv2 v, i32 scale) {
	return iv2_new(v.x * scale, v.y * scale);
}

static inline iv2 iv2_add(iv2 a, iv2 b) {
	return iv2_new(a.x + b.x, a.y + b.y);
}

static inline iv2 iv2_sub(iv2 a, iv2 b) {
	return iv2_new(a.x - b.x, a.y - b.y);
}

static inline f32 iv2_distance(iv2 a, iv2 b) {
	return v2_distance(v2_from_iv2(a), v2_from_iv2(b));
}

static inline v3 v3_new(f32 x, f32 y, f32 z) {
    return (v3){{{ x, y, z }}};
}

static inline v3 v3_zero() {
	return v3_new(0.0f, 0.0f, 0.0f);
}

static inline v3 v3_fill(f32 v) {
	return v3_new(v, v, v);
}

static inline v3 v3_identity() {
	return v3_fill(1.0f);
}

static inline void v3_copy(f32* dst, v3 v) {
	dst[0] = v.x;
	dst[1] = v.y;
	dst[2] = v.z;
}

static inline v3 v3_add(v3 a, v3 b) {
	return v3_new(a.x + b.x, a.y + b.y, a.z + b.z);
}

static inline v3 v3_sub(v3 a, v3 b) {
	return v3_new(a.x - b.x, a.y - b.y, a.z - b.z);
}

static inline f32 v3_magnitude(v3 v) {
	return sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

static inline v3 v3_scale(v3 v, f32 s) {
	return v3_new(v.x * s, v.y * s, v.z * s);
}

static inline v3 v3_normalize(v3 v) {
	f32 mag = v3_magnitude(v);
	if(mag == 0.0f) {
		return v3_zero();
	}
	return v3_new(v.x / mag, v.y / mag, v.z / mag);
}

static inline v3 v3_cross(v3 a, v3 b) {
	return v3_new(
		a.y * b.z - a.z * b.y,
		a.z * b.x - a.x * b.z,
		a.x * b.y - a.y * b.x
	);
}

static inline v3 v3_lerp(v3 a, v3 b, f32 t) {
	return v3_new(lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t));
}

static inline f32 v3_dot(v3 a, v3 b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

static inline f32 v3_distance_squared(v3 a, v3 b) {
	f32 dx = a.x - b.x;
	f32 dy = a.y - b.y;
	f32 dz = a.z - b.z;
	return dx * dx + dy * dy + dz * dz;
}

static inline f32 v3_distance(v3 a, v3 b) {
	return sqrt(v3_distance_squared(a, b));
}

static inline v4 v4_new(f32 x, f32 y, f32 z, f32 w) {
	return (v4){{{ x, y, z, w }}};
}

static inline v4 v4_zero() {
	return v4_new(0.0f, 0.0f, 0.0f, 0.0f);
}

static inline v4 v4_identity() {
	return v4_new(1.0f, 1.0f, 1.0f, 1.0f);
}

static inline v4 v4_lerp(v4 a, v4 b, f32 t) {
	return v4_new(lerp(a.x, b.x, t), lerp(a.y, b.y, t), lerp(a.z, b.z, t), lerp(a.w, b.w, t));
}

static inline void v4_copy(f32* dst, v4 v) {
	dst[0] = v.x;
	dst[1] = v.y;
	dst[2] = v.z;
	dst[3] = v.w;
}

iv3 iv3_new(i32 x, i32 y, i32 z) {
    return (iv3){{ .x = x, .y = y, .z = z }};
}

void m4_identity(f32* res) {
	for(i8 i = 0; i < 16; i++) {
		res[i] = 0.0f;
	}
	res[0] = 1.0f;
	res[5] = 1.0f;
	res[10] = 1.0f;
	res[15] = 1.0f;
}

void m4_perspective(f32 fovy, f32 aspect, f32 zfar, f32 znear, f32* res) {
	ASSERT(zfar != znear, "zfar == znear");

	f32 rad = fovy;
	f32 tan_half_fovy = tan(rad / 2.0f);

	for(i8 i = 0; i < 16; i++) {
		res[i] = 0.0f;
	}
	res[0] = 1.0f / (aspect * tan_half_fovy);
	res[5] = 1.0f / (tan_half_fovy);
	res[10] = - (zfar + znear) / (zfar - znear);
	res[11] = - 1.0f;
	res[14] = - (2.0f * zfar * znear) / (zfar - znear);
}

void m4_lookat(v3 origin, v3 target, v3 up, f32* res) {
	v3 dir = v3_sub(target, origin);
	v3 f = v3_normalize(dir);
	v3 u = v3_normalize(up); 
	v3 cross_fu = v3_cross(f, u);
	v3 s = v3_normalize(cross_fu);
	u = v3_cross(s, f);

	res[0] = s.x;
	res[4] = s.y;
	res[8] = s.z;
	res[1] = u.x;
	res[5] = u.y;
	res[9] = u.z;
	res[2] = -f.x;
	res[6] = -f.y;
	res[10] = -f.z;
	res[12] = -v3_dot(s, origin);
	res[13] = -v3_dot(u, origin);
	res[14] = v3_dot(f, origin);
}

void m4_mul(f32* a, f32* b, f32* res) {
	// NOTO: just do the algorithm
	f32 a00 = a[0];
	f32 a01 = a[1];
	f32 a02 = a[2]; 
	f32 a03 = a[3];
	f32 a10 = a[4];
	f32 a11 = a[5];
	f32 a12 = a[6];
	f32 a13 = a[7];
	f32 a20 = a[8];
	f32 a21 = a[9];
	f32 a22 = a[10];
	f32 a23 = a[11];
	f32 a30 = a[12];
	f32 a31 = a[13];
	f32 a32 = a[14];
	f32 a33 = a[15];

	f32 b00 = b[0];
	f32 b01 = b[1];
	f32 b02 = b[2]; 
	f32 b03 = b[3];
	f32 b10 = b[4];
	f32 b11 = b[5];
	f32 b12 = b[6];
	f32 b13 = b[7];
	f32 b20 = b[8];
	f32 b21 = b[9];
	f32 b22 = b[10];
	f32 b23 = b[11];
	f32 b30 = b[12];
	f32 b31 = b[13];
	f32 b32 = b[14];
	f32 b33 = b[15];

	res[0] = a00 * b00 + a10 * b01 + a20 * b02 + a30 * b03;
	res[1] = a01 * b00 + a11 * b01 + a21 * b02 + a31 * b03;
	res[2] = a02 * b00 + a12 * b01 + a22 * b02 + a32 * b03;
	res[3] = a03 * b00 + a13 * b01 + a23 * b02 + a33 * b03;
	res[4] = a00 * b10 + a10 * b11 + a20 * b12 + a30 * b13;
	res[5] = a01 * b10 + a11 * b11 + a21 * b12 + a31 * b13;
	res[6] = a02 * b10 + a12 * b11 + a22 * b12 + a32 * b13;
	res[7] = a03 * b10 + a13 * b11 + a23 * b12 + a33 * b13;
	res[8] = a00 * b20 + a10 * b21 + a20 * b22 + a30 * b23;
	res[9] = a01 * b20 + a11 * b21 + a21 * b22 + a31 * b23;
	res[10] = a02 * b20 + a12 * b21 + a22 * b22 + a32 * b23;
	res[11] = a03 * b20 + a13 * b21 + a23 * b22 + a33 * b23;
	res[12] = a00 * b30 + a10 * b31 + a20 * b32 + a30 * b33;
	res[13] = a01 * b30 + a11 * b31 + a21 * b32 + a31 * b33;
	res[14] = a02 * b30 + a12 * b31 + a22 * b32 + a32 * b33;
	res[15] = a03 * b30 + a13 * b31 + a23 * b32 + a33 * b33;
}

static inline void m4_translation(v3 v, f32* res) {
	res[0] = 1.0f;
	res[1] = 0.0f;
	res[2] = 0.0f;
	res[3] = 0.0f;
	res[4] = 0.0f;
	res[5] = 1.0f;
	res[6] = 0.0f;
	res[7] = 0.0f;
	res[8] = 0.0f;
	res[9] = 0.0f;
	res[10] = 1.0f;
	res[11] = 0.0f;
	res[12] = v.x;
	res[13] = v.y;
	res[14] = v.z;
	res[15] = 1.0f;
}

void m4_scale(v3 v, f32* res) {
	for(i8 i = 0; i < 16; i++) {
		res[i] = 0.0f;
	}
	res[0] = v.x;
	res[5] = v.y;
	res[10] = v.z;
	res[15] = 1.0f;
}

void m4_rotation(f32 x, f32 y, f32 z, f32* res) {
	f32 cosx = cos(x);
	f32 cosy = cos(y);
	f32 cosz = cos(z);
	f32 sinx = sin(x);
	f32 siny = sin(y);
	f32 sinz = sin(z);

    res[0] = cosy * cosx;
    res[1] = cosz * sinx + sinz * siny * cosx;
    res[2] = sinz * sinx - cosz * siny * cosx;
    res[3] = 0;
    res[4] = -cosy * sinx;
    res[5] = cosz * cosx - sinz* siny * sinx;
    res[6] = sinz * cosx + cosz* siny * sinx;
    res[7] = 0;
    res[8] = siny;
    res[9] = -sinz * cosy;
    res[10] = cosz * cosy;
    res[11] = 0;
    res[12] = 0;
    res[13] = 0;
    res[14] = 0;
    res[15] = 1;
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
    //window->window = SDL_CreateWindow("Emscripten", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 240, 240, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
    SDL_Init(SDL_INIT_VIDEO);
    window->window = SDL_CreateWindow("Emscripten", 240, 240, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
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
            case SDL_EVENT_MOUSE_MOTION: {
                win_event.type    = WINDOW_MOUSE_MOTION;
                win_event.mouse_position.x = event.motion.x;
                win_event.mouse_position.y = event.motion.y;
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
