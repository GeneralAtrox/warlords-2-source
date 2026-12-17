#ifndef WARLORDS2_DELUXE_BLOCK_HOOKS_H
#define WARLORDS2_DELUXE_BLOCK_HOOKS_H

#include <stdint.h>

/* Native handles are stable pointers. The Borland checker uses the same
   allocation ABI for Classic and Deluxe, including the w2c_ prefix. */
uint8_t *w2c_blockAlloc(uint32_t size);
void w2c_blockFree(uint8_t *block);

#ifdef W2C_COMPARE
void w2c_blockHooks(uint8_t *(*alloc)(uint32_t), void (*release)(uint8_t *));

/* Define one setter per lane-local callee. The checker supplies its original
   DOS implementation, while the game calls the native implementation. */
#define W2D_CALLEE(ret, name, params) extern ret (*name##_original) params
#define W2D_CALLEE_HOOK(ret, name, params) \
    ret (*name##_original) params; \
    void name##_hook(ret (*fn) params) { name##_original = fn; }
#define W2D_CALL(name) (*name##_original)
#else
#define W2D_CALLEE(ret, name, params) ret name params
#define W2D_CALLEE_HOOK(ret, name, params) extern ret name params;
#define W2D_CALL(name) name
#endif

#endif
