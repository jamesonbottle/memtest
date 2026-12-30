#pragma once

#if !defined(_M_X64) || defined(_M_ARM64EC)
#error "memtest supports Windows x64 only"
#endif
