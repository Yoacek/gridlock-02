#pragma once
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <objidl.h>
#include <mmsystem.h>
#include <GL/gl.h>
#include <GL/glext.h>
#include <GL/wglext.h>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <io.h>
#include <sys/stat.h>
#include <fcntl.h>
#include "drawing.hpp"
#undef near
#undef far
#undef RGB
#undef ERROR
#undef small
#undef interface
#undef OPAQUE
#undef TRANSPARENT
#undef DIFFERENCE
#include "gl_loader.hpp"
enum {PROT_READ,PROT_WRITE,MAP_ANON,MAP_PRIVATE};
inline void* mmap(void*,size_t n,int,int,int,int){void*p=VirtualAlloc(0,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE);if(!p)throw std::bad_alloc();return p;}
inline void munmap(void*p,size_t){VirtualFree(p,0,MEM_RELEASE);}
using AudioUnit=HWAVEOUT;

#undef FAR
