#ifndef WARLORDS2_CLASSIC_BLOCK_HOOKS_H
#define WARLORDS2_CLASSIC_BLOCK_HOOKS_H
#include <stdint.h>

/* Two conventions for block-form rebuilds (functions that take the original's globals as blocks with the
   original byte layout). tools/check_hooks.py is the checker's side of both.

   1. Memory handles (the 1d28 memory manager: mem_alloc, its release at 1d28:048e, mem_lock, mem_unlock).
      The manager moves unlocked blocks around conventional memory, EMS and disk; lock pins a block and gives
      its address, unlock lets it move again. Native memory never moves, so in C a handle is the block itself:
      - a global that holds a handle holds the block pointer (the C function takes uint8_t ** for it);
      - mem_lock is reading that pointer: a function that locks and works on the block takes the block;
      - mem_unlock has no native effect and no C statement; a function that only unlocks has an empty body;
      - allocation and release are w2c_blockAlloc / w2c_blockFree (zeroed memory; the checker pairs each
        call with the original's allocation in order and size).

   2. Original callees. A rebuilt function may call a callee before that callee has a block-form C rebuild.
      W2C_CALLEE declares the callee's block-form entry with the original's own arguments (words, and far
      pointers as C pointers into blocks); the callee reaches its globals itself. W2C_CALL(name) calls it.
      In game builds that is a direct call to the block-form C function `name`, which the callee's rebuild
      provides (its turn-model C, if any, is the behaviour reference); until it exists the caller is not linked
      into the game. In the compare DLL (W2C_COMPARE) the call goes through a hook the checker points at the
      original code in Unicorn, on the same block memory, so both sides see the same callee behaviour.
      W2C_CALLEE_HOOK defines that hook: once per callee in the whole library, next to its first caller. */

uint8_t *w2c_blockAlloc(uint32_t size);
void w2c_blockFree(uint8_t *block);

#ifdef W2C_COMPARE
#define W2C_CALLEE(ret, name, params) extern ret (*name##_original) params
#define W2C_CALLEE_HOOK(ret, name, params) \
    ret (*name##_original) params; \
    void name##_hook(ret (*fn) params) { name##_original = fn; }
#define W2C_CALL(name) (*name##_original)
#else
#define W2C_CALLEE(ret, name, params) ret name params
#define W2C_CALLEE_HOOK(ret, name, params) extern ret name params;
#define W2C_CALL(name) name
#endif

#endif
