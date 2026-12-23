"""Apply the narrow platform hooks once to an unmodified upstream gridlock.cpp."""
from pathlib import Path
import re
p=Path(__file__).resolve().parents[1]/'gridlock.cpp'
s=p.read_text(encoding='utf-8')
if '#include "windows/platform.hpp"' in s: raise SystemExit('already applied')
s=s.replace('#ifndef __APPLE__\n#error', '#if defined(_WIN32)\n#include "windows/platform.hpp"\n#elif !defined(__APPLE__)\n#error',1).replace('#endif\n\n#define GL_SILENCE_DEPRECATION','#else\n#define GL_SILENCE_DEPRECATION',1).replace('#include <unistd.h>', '#include <unistd.h>\n#endif',1)
i=s.index('  static OSStatus cb(');j=s.index('  ~Audio()',i)
s=s[:i]+'#ifdef _WIN32\n#include "windows/audio.inc"\n#else\n'+s[i:j]+'#endif\n'+s[j:]
i=s.index('    const char *h = getenv("HOME");');j=s.index('\n  }',i);s=s[:i]+'''#ifdef _WIN32
    const char* local=std::getenv("LOCALAPPDATA"); return local ? (std::string(local)+"/GRIDLOCK 02") : "";
#else
'''+s[i:j]+'\n#endif'+s[j:]
i=s.index('    for (size_t i = 1; i <= dir.size();');j=s.index('\n  }',i)
s=s[:i]+'''#ifdef _WIN32
    std::error_code ec;std::filesystem::create_directories(dir,ec);if(ec)return false;
    auto dst=std::filesystem::path(dir)/name,tmp=dst;tmp+=L".tmp."+std::to_wstring(GetCurrentProcessId());
    FILE*f=_wfopen(tmp.c_str(),L"wb");if(!f)return false; bool ok=fwrite(s.data(),1,s.size(),f)==s.size()&&fflush(f)==0&&_commit(_fileno(f))==0;
    ok=fclose(f)==0&&ok; if(ok)ok=MoveFileExW(tmp.c_str(),dst.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=0;
    if(!ok)std::filesystem::remove(tmp,ec);return ok;
#else
'''+s[i:j]+'\n#endif'+s[j:]
s=s.replace('#ifndef GAME_TEST\n// ---- Cocoa', '#if defined(_WIN32) && !defined(GAME_TEST)\n#include "windows/window.inc"\n#elif !defined(GAME_TEST)\n// ---- Cocoa',1)
p.write_bytes(s.encode('utf-8'))
