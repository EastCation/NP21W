// 関数群のメモリ配置で性能がかなり変わる ダミー関数で調整できるようにする
#define NP2_LAYOUT_PAD_X86 0
#define NP2_LAYOUT_PAD_X64 36

#if defined(_M_IX86)
#define NP2_LAYOUT_PAD NP2_LAYOUT_PAD_X86
#elif defined(_M_X64)
#define NP2_LAYOUT_PAD NP2_LAYOUT_PAD_X64
#else
#error Unsupported architecture
#endif

#include <intrin.h>
#pragma intrinsic(__nop)

#if NP2_LAYOUT_PAD < 0 || NP2_LAYOUT_PAD > 4096
#error Invalid NP2_LAYOUT_PAD
#endif

#define NP2_NOP_1 __nop();
#define NP2_NOP_2 NP2_NOP_1 NP2_NOP_1
#define NP2_NOP_4 NP2_NOP_2 NP2_NOP_2
#define NP2_NOP_8 NP2_NOP_4 NP2_NOP_4
#define NP2_NOP_16 NP2_NOP_8 NP2_NOP_8
#define NP2_NOP_32 NP2_NOP_16 NP2_NOP_16
#define NP2_NOP_64 NP2_NOP_32 NP2_NOP_32
#define NP2_NOP_128 NP2_NOP_64 NP2_NOP_64
#define NP2_NOP_256 NP2_NOP_128 NP2_NOP_128
#define NP2_NOP_512 NP2_NOP_256 NP2_NOP_256
#define NP2_NOP_1024 NP2_NOP_512 NP2_NOP_512
#define NP2_NOP_2048 NP2_NOP_1024 NP2_NOP_1024
#define NP2_NOP_4096 NP2_NOP_2048 NP2_NOP_2048

__declspec(noinline) void __cdecl np2_layout_pad(void) {
    __nop(); __nop(); __nop(); __nop(); __nop(); __nop(); __nop();
#if (NP2_LAYOUT_PAD & 4096) != 0
    NP2_NOP_4096
#endif
#if (NP2_LAYOUT_PAD & 2048) != 0
    NP2_NOP_2048
#endif
#if (NP2_LAYOUT_PAD & 1024) != 0
    NP2_NOP_1024
#endif
#if (NP2_LAYOUT_PAD & 512) != 0
    NP2_NOP_512
#endif
#if (NP2_LAYOUT_PAD & 256) != 0
    NP2_NOP_256
#endif
#if (NP2_LAYOUT_PAD & 128) != 0
    NP2_NOP_128
#endif
#if (NP2_LAYOUT_PAD & 64) != 0
    NP2_NOP_64
#endif
#if (NP2_LAYOUT_PAD & 32) != 0
    NP2_NOP_32
#endif
#if (NP2_LAYOUT_PAD & 16) != 0
    NP2_NOP_16
#endif
#if (NP2_LAYOUT_PAD & 8) != 0
    NP2_NOP_8
#endif
#if (NP2_LAYOUT_PAD & 4) != 0
    NP2_NOP_4
#endif
#if (NP2_LAYOUT_PAD & 2) != 0
    NP2_NOP_2
#endif
#if (NP2_LAYOUT_PAD & 1) != 0
    NP2_NOP_1
#endif
}
