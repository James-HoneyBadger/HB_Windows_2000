// SPDX-License-Identifier: GPL-3.0-or-later
// Run from the canonical apps/sunrise Go module, with an absolute output path.
package main

import (
    "os"
    "github.com/James-HoneyBadger/hb-sunrise/pkg/converters/msmoney/synthetic"
)

func main() {
    if len(os.Args) != 2 { panic("provide an output path") }
    if err := os.WriteFile(os.Args[1], synthetic.MoneyFile(), 0600); err != nil { panic(err) }
}
