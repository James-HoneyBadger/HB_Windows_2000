/* SPDX-FileCopyrightText: 2020-2026 Honey Badger Universe LLC
   SPDX-License-Identifier: GPL-3.0-or-later
   Port of the SunRise MSISAM header and catalog inspection logic. */
#include "reader.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PAGE 4096
#define MAX_BYTES (512L * 1024L * 1024L)
typedef unsigned char byte;

static unsigned u16(const byte *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static unsigned long u32(const byte *p) {
    return (unsigned long)p[0] | ((unsigned long)p[1] << 8) | ((unsigned long)p[2] << 16) |
           ((unsigned long)p[3] << 24);
}
static void header_decode(byte *data) {
    static const byte key[4] = {0xc7, 0xda, 0x39, 0x6b};
    byte s[256], t;
    unsigned i, j = 0, a = 0, b = 0;
    for (i = 0; i < 256; ++i)
        s[i] = (byte)i;
    for (i = 0; i < 256; ++i) {
        j = (j + s[i] + key[i % 4]) & 255;
        t = s[i];
        s[i] = s[j];
        s[j] = t;
    }
    for (i = 0; i < 128; ++i) {
        a = (a + 1) & 255;
        b = (b + s[a]) & 255;
        t = s[a];
        s[a] = s[b];
        s[b] = t;
        data[0x18 + i] ^= s[(s[a] + s[b]) & 255];
    }
}
static int read_page(FILE *f, unsigned long page, unsigned long count, byte *out) {
    return page < count && fseek(f, (long)(page * PAGE), SEEK_SET) == 0 &&
           fread(out, 1, PAGE, f) == PAGE;
}
static int bounds(const byte *p, unsigned slot, unsigned *start, unsigned *end) {
    unsigned n = u16(p + 12);
    if (n > (PAGE - 14) / 2 || slot >= n)
        return 0;
    *start = u16(p + 14 + 2 * slot) & 0x3fff;
    *end = slot ? (u16(p + 12 + 2 * slot) & 0x3fff) : PAGE;
    return *start >= 14 + 2 * n && *start < *end && *end <= PAGE;
}
/* Escape non-ASCII code units rather than misrepresent them in an ANSI GUI. */
static int text_label(const byte *p, unsigned n, char *out, unsigned cap) {
    unsigned i = 0, j = 0, c;
    int compressed = 1;
    while (i < n) {
        if (p[i] == 0) {
            compressed = !compressed;
            ++i;
            continue;
        }
        if (compressed)
            c = p[i++];
        else {
            if (i + 1 >= n)
                return 0;
            c = u16(p + i);
            i += 2;
        }
        if (c >= 32 && c < 127 && c != '\\') {
            if (j + 1 >= cap)
                return 0;
            out[j++] = (char)c;
        } else {
            if (j + 6 >= cap)
                return 0;
            sprintf(out + j, "\\u%04X", c);
            j += 6;
        }
    }
    out[j] = 0;
    return j != 0;
}
static int catalog_entry(const byte *p, unsigned start, unsigned end, unsigned long count,
                         unsigned long *object, char *name) {
    unsigned cols, mask, vars, table, trailer, first, last, i, prev = 0;
    if (end - start < 7)
        return 0;
    cols = u16(p + start);
    if (!cols || cols > 1024)
        return 0;
    mask = (cols + 7) / 8;
    if (end - start < mask + 6)
        return 0;
    mask = end - mask;
    vars = u16(p + mask - 2);
    if (!vars || vars > cols || mask < 4 + 2 * vars + start + 2)
        return 0;
    table = mask - 4;
    trailer = table - 2 * vars;
    for (i = 0; i <= vars; ++i) {
        unsigned off = u16(p + table - 2 * i);
        if (off < 2 || off > trailer - start || (i && off < prev))
            return 0;
        prev = off;
    }
    first = u16(p + table);
    last = u16(p + table - 2);
    if (first < 6)
        return 0;
    *object = u32(p + start + 2);
    if (*object >= count || !*object)
        return 0;
    return text_label(p + start + first, last - first, name, 256);
}
int inspect_money(const char *path, report_fn report, void *ctx) {
    FILE *f;
    byte *p, *target, *def;
    long size;
    unsigned long pages, i, counts[256], objects = 0, issues = 0, deleted = 0;
    char msg[512], name[256];
    int result = 1;
    f = fopen(path, "rb");
    if (!f) {
        report(ctx, "ERROR: cannot open source");
        return 1;
    }
    p = (byte *)malloc(PAGE * 3);
    if (!p) {
        fclose(f);
        report(ctx, "ERROR: out of memory");
        return 1;
    }
    target = p + PAGE;
    def = target + PAGE;
    if (fseek(f, 0, SEEK_END) || (size = ftell(f)) < 0 || size > MAX_BYTES) {
        report(ctx, "ERROR: invalid size or exceeds 512 MiB limit");
        goto done;
    }
    rewind(f);
    if (size >= 4 && fread(p, 1, 4, f) == 4 && !memcmp(p, "MSCF", 4)) {
        report(ctx, "Microsoft Cabinet (.mbf) backup detected.");
        report(ctx, "Backup decompression is not implemented in this preview.");
        goto done;
    }
    pages = (unsigned long)size / PAGE;
    if (!read_page(f, 0, pages, p) || memcmp(p + 4, "MSISAM Database", 15)) {
        report(ctx, "ERROR: not a supported MSISAM database");
        goto done;
    }
    if (p[0x14] != 1) {
        report(ctx, "ERROR: unsupported database engine version");
        goto done;
    }
    header_decode(p);
    if (u32(p + 0x3e)) {
        report(ctx, "ERROR: encrypted database unsupported");
        goto done;
    }
    sprintf(msg, "MSISAM / Jet 4 | %ld bytes | %lu pages", size, pages);
    report(ctx, msg);
    sprintf(msg, "Code page %u | Language ID 0x%04X", u16(p + 0x3c), u16(p + 0x6e));
    report(ctx, msg);
    if (size % PAGE)
        report(ctx, "NOTE: partial trailing page excluded.");
    memset(counts, 0, sizeof(counts));
    report(ctx, "Catalog (object, definition page, declared row count):");
    for (i = 0; i < pages; ++i) {
        unsigned n, j;
        if (!read_page(f, i, pages, p)) {
            report(ctx, "ERROR: cannot read page");
            goto done;
        }
        ++counts[p[0]];
        if (p[0] != 1 || u32(p + 4) != 2)
            continue;
        n = u16(p + 12);
        if (n > (PAGE - 14) / 2) {
            sprintf(msg, "WARNING: invalid catalog row count on page %lu", i);
            report(ctx, msg);
            ++issues;
            continue;
        }
        for (j = 0; j < n; ++j) {
            const byte *row = p;
            unsigned start, end, flags = u16(p + 14 + 2 * j);
            unsigned long object, ref;
            if (flags & 0x8000) {
                ++deleted;
                continue;
            }
            if (!bounds(p, j, &start, &end))
                goto badrow;
            if (flags & 0x4000) {
                if (end - start < 4)
                    goto badrow;
                ref = u32(p + start);
                if (!read_page(f, ref >> 8, pages, target) || target[0] != 1 ||
                    !bounds(target, (unsigned)(ref & 255), &start, &end))
                    goto badrow;
                if (u16(target + 14 + 2 * (ref & 255)) & 0xc000)
                    goto badrow;
                row = target;
            }
            if (!catalog_entry(row, start, end, pages, &object, name))
                goto badrow;
            if (!read_page(f, object, pages, def))
                goto badrow;
            if (def[0] == 2) {
                sprintf(msg, "  %s | page %lu | %lu declared rows", name, object, u32(def + 16));
            } else {
                sprintf(msg, "  %s | page %lu | non-table object", name, object);
            }
            report(ctx, msg);
            ++objects;
            continue;
        badrow:
            sprintf(msg, "WARNING: unreadable catalog slot %u on page %lu", j, i);
            report(ctx, msg);
            ++issues;
        }
    }
    for (i = 0; i < 256; ++i)
        if (counts[i]) {
            sprintf(msg, "Page type 0x%02lX: %lu", i, counts[i]);
            report(ctx, msg);
        }
    sprintf(msg, "Catalog objects: %lu | Deleted slots: %lu | Warnings: %lu", objects, deleted,
            issues);
    report(ctx, msg);
    if (!objects)
        report(ctx, "WARNING: no readable catalog objects.");
    report(ctx, "Inspection only: no account balances or transaction values decoded.");
    result = (issues || !objects) ? 2 : 0;
done:
    free(p);
    fclose(f);
    return result;
}
