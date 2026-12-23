"""Regenerate the short GL procedure table from the upstream program and Khronos headers supplied by MinGW."""
import re,sys
from pathlib import Path
p=Path(__file__).resolve().parents[1]
src=(p/'gridlock.cpp').read_text(encoding='utf8')
base=Path(sys.argv[1]).read_text(errors='ignore')
ext=Path(sys.argv[2]).read_text(errors='ignore')
names=set(re.findall(r'\b(gl[A-Z]\w+)\s*\(',src))
names=sorted(n for n in names if not re.search(r'\b'+n+r'\s*\(',base))
h=['#pragma once','// Windows opengl32 exports v1.1 directly. Driver extension entry points follow.']
for n in names:
 t='PFN'+n.upper()+'PROC'
 if t not in ext:raise Exception(n)
 h.append(f'static {t} {n};')
h+=['static void loadGameGL(){']
for n in names:h.append(f'  if(!({n}=reinterpret_cast<decltype({n})>(wglGetProcAddress("{n}")))) throw std::runtime_error("Missing OpenGL: {n}");')
h+=['}']
(p/'windows/gl_loader.hpp').write_text('\n'.join(h)+'\n')
