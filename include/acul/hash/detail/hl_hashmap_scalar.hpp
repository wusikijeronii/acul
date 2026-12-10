#pragma once

#include "../../bit.hpp"
#include "../../cstring.hpp"
#include "hl_hashmap_ctrl.hpp"

namespace acul::detail
{
    static inline u32 byte_eq_mask8(u64 x, u8 tag)
    {
        const u64 T = 0x0101010101010101ull * tag;
        const u64 K1 = 0x0101010101010101ull;
        const u64 K2 = 0x8080808080808080ull;
        u64 y = x ^ T;
        u64 z = (y - K1) & ~y & K2;
        u64 m = (z >> 7) & 0x0101010101010101ull;
        return (u32)((m * 0x0102040810204080ull) >> 56);
    }

    static inline u32 byte_is_7F_mask8(u64 x)
    {
        const u64 T = 0x7F7F7F7F7F7F7F7Full;
        const u64 K1 = 0x0101010101010101ull;
        const u64 K2 = 0x8080808080808080ull;
        u64 y = x ^ T;
        u64 z = (y - K1) & ~y & K2;
        u64 m = (z >> 7) & 0x0101010101010101ull;
        return (u32)((m * 0x0102040810204080ull) >> 56);
    }

    static inline u64 load_u64(const void *p)
    {
        u64 v;
        memcpy(&v, p, sizeof(v));
        return v;
    }

    inline void masks64_tag_empty(u8 tag, const u8 *ctrl, u32 &m0, u32 &e0, u32 &m1, u32 &e1)
    {
        u32 a0 = byte_eq_mask8(load_u64(ctrl + 0), tag);
        u32 a1 = byte_eq_mask8(load_u64(ctrl + 8), tag);
        u32 a2 = byte_eq_mask8(load_u64(ctrl + 16), tag);
        u32 a3 = byte_eq_mask8(load_u64(ctrl + 24), tag);
        m0 = a0 | (a1 << 8) | (a2 << 16) | (a3 << 24);

        u32 b0 = byte_is_7F_mask8(load_u64(ctrl + 0));
        u32 b1 = byte_is_7F_mask8(load_u64(ctrl + 8));
        u32 b2 = byte_is_7F_mask8(load_u64(ctrl + 16));
        u32 b3 = byte_is_7F_mask8(load_u64(ctrl + 24));
        e0 = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);

        u32 c0 = byte_eq_mask8(load_u64(ctrl + 32), tag);
        u32 c1 = byte_eq_mask8(load_u64(ctrl + 40), tag);
        u32 c2 = byte_eq_mask8(load_u64(ctrl + 48), tag);
        u32 c3 = byte_eq_mask8(load_u64(ctrl + 56), tag);
        m1 = c0 | (c1 << 8) | (c2 << 16) | (c3 << 24);

        u32 d0 = byte_is_7F_mask8(load_u64(ctrl + 32));
        u32 d1 = byte_is_7F_mask8(load_u64(ctrl + 40));
        u32 d2 = byte_is_7F_mask8(load_u64(ctrl + 48));
        u32 d3 = byte_is_7F_mask8(load_u64(ctrl + 56));
        e1 = d0 | (d1 << 8) | (d2 << 16) | (d3 << 24);
    }

    inline void masks64_empty(const u8 *ctrl, u32 &e0, u32 &e1)
    {
        u32 b0 = byte_is_7F_mask8(load_u64(ctrl + 0));
        u32 b1 = byte_is_7F_mask8(load_u64(ctrl + 8));
        u32 b2 = byte_is_7F_mask8(load_u64(ctrl + 16));
        u32 b3 = byte_is_7F_mask8(load_u64(ctrl + 24));
        e0 = b0 | (b1 << 8) | (b2 << 16) | (b3 << 24);

        u32 d0 = byte_is_7F_mask8(load_u64(ctrl + 32));
        u32 d1 = byte_is_7F_mask8(load_u64(ctrl + 40));
        u32 d2 = byte_is_7F_mask8(load_u64(ctrl + 48));
        u32 d3 = byte_is_7F_mask8(load_u64(ctrl + 56));
        e1 = d0 | (d1 << 8) | (d2 << 16) | (d3 << 24);
    }

#define CTRL_SCAN_BLOCK_SIZE 32

    inline size_t ctrl_skip_to_valid(const u8 *ctrl, size_t idx, size_t cap)
    {
        const u32 BLK = 32;

        while (idx < cap && (idx & 7u))
        {
            if (ctrl[idx] < 0x7F) return idx;
            ++idx;
        }

        while (idx + BLK <= cap)
        {
            const u32 em0 = byte_is_7F_mask8(load_u64(ctrl + idx + 0));
            const u32 em1 = byte_is_7F_mask8(load_u64(ctrl + idx + 8));
            const u32 em2 = byte_is_7F_mask8(load_u64(ctrl + idx + 16));
            const u32 em3 = byte_is_7F_mask8(load_u64(ctrl + idx + 24));
            const u32 em = em0 | (em1 << 8) | (em2 << 16) | (em3 << 24); // 1=EMPTY
            const u32 occ = ~em;                                         // 1=OCCUPIED
            if (occ) return idx + (size_t)ctz32(occ);
            idx += BLK;
        }

        while (idx + 8 <= cap)
        {
            const u32 em = byte_is_7F_mask8(load_u64(ctrl + idx));
            const u32 occ = (~em) & 0xFFu;
            if (occ) return idx + (size_t)ctz32(occ);
            idx += 8;
        }

        while (idx < cap)
        {
            if (ctrl[idx] < 0x7F) return idx;
            ++idx;
        }
        return idx;
    }

    inline void ctrl_init_mask_from_current(const u8 *ctrl, size_t cap, size_t idx, ctrl_scan_state_t *st)
    {
        const u32 BLK = 32;

        const size_t base = idx & ~(size_t)(BLK - 1u);
        st->base = base;

        const u32 limit = (u32)((base + BLK <= cap) ? BLK : (cap - base));
        u32 m = 0;

        if (limit == BLK)
        {
            const u32 em0 = byte_is_7F_mask8(load_u64(ctrl + base + 0));
            const u32 em1 = byte_is_7F_mask8(load_u64(ctrl + base + 8));
            const u32 em2 = byte_is_7F_mask8(load_u64(ctrl + base + 16));
            const u32 em3 = byte_is_7F_mask8(load_u64(ctrl + base + 24));
            const u32 em = em0 | (em1 << 8) | (em2 << 16) | (em3 << 24); // 1=EMPTY
            m = ~em;                                                     // 1=OCCUPIED
        }
        else
        {
            for (u32 k = 0; k < limit; ++k)
                if (ctrl[base + k] < 0x7F) m |= (1u << k);
        }

        const u32 shift = (u32)(idx - base);
        if (shift + 1u >= limit) m = 0;
        else m &= ~((1u << (shift + 1u)) - 1u);

        st->mask = m;
    }

    inline u32 ctrl_block_mask(const u8 *ctrl, size_t cap, size_t base)
    {
        const u32 BLK = 32;
        const u32 limit = (u32)((base + BLK <= cap) ? BLK : (cap - base));
        if (limit == BLK)
        {
            const u32 em0 = byte_is_7F_mask8(load_u64(ctrl + base + 0));
            const u32 em1 = byte_is_7F_mask8(load_u64(ctrl + base + 8));
            const u32 em2 = byte_is_7F_mask8(load_u64(ctrl + base + 16));
            const u32 em3 = byte_is_7F_mask8(load_u64(ctrl + base + 24));
            const u32 em = em0 | (em1 << 8) | (em2 << 16) | (em3 << 24); // 1=EMPTY
            return ~em;                                                  // 1=OCCUPIED
        }
        else
        {
            u32 m = 0;
            for (u32 k = 0; k < limit; ++k)
                if (ctrl[base + k] < 0x7F) m |= (1u << k);
            return m;
        }
    }
} // namespace acul::detail
