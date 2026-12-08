/* SPDX-License-Identifier: GPL-3.0-or-later */
#ifndef SUNRISE_READER_H
#define SUNRISE_READER_H
typedef void (*report_fn)(void *, const char *);
/* 0 = inspection completed, 1 = unsupported/error, 2 = partial inspection */
int inspect_money(const char *path, report_fn report, void *context);
#endif
