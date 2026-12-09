# Convert testscalability CSV output into a markdown report.
#
#   awk -F, -v cc="$CC" -v cflags="$OPT_CFLAGS" -v arch="$(uname -m)" \
#       -f scalability_md.awk scalability.csv > scalability.md
#
# CSV columns (see csv_header in testscalability.c):
#   1 libs  2 extra_maps  3 maps_lines  4 objects  5 reps
#   6 uncached_median_ms  7 uncached_min_ms  8 cached_median_ms  9 cached_min_ms
#   10 uncached_us_per_open  11 cached_us_per_open  12 speedup
# A row passes when the cached median is strictly lower than the uncached one
# (the same rule as `testscalability --assert`).

BEGIN {
    rows = 0
    failed = 0
}

NR == 1 { next }   # CSV header
NF < 12 { next }   # incomplete line (e.g. a crashed run)

{
    ok = ($8 + 0 < $6 + 0)
    if (!ok) {
        failed++
    }
    line[++rows] = sprintf("| %s | %s | %s | %s | %s | %s | %s | %s | %s | %s× | %s |",
                           $1, $2, $4, $3, $5, $6, $8, $10, $11, $12,
                           ok ? "✅ pass" : "❌ fail")
}

END {
    printf "## plthook scalability: cached vs uncached `plthook_open_by_address()`\n\n"
    printf "- **Compiler:** `%s`\n", (cc != "" ? cc : "cc")
    printf "- **OPT_CFLAGS:** `%s`\n", (cflags != "" ? cflags : "(none)")
    printf "- **Arch:** `%s`\n", (arch != "" ? arch : "unknown")
    printf "- **Rule:** cached median < uncached median for every experiment\n"
    if (rows == 0) {
        printf "- **Result:** ❌ no experiments produced results\n"
        exit
    }
    printf "- **Result:** %s (%d/%d passed)\n\n", (failed ? "❌ FAIL" : "✅ PASS"), rows - failed, rows
    printf "| Libraries | Extra maps | Objects | Maps lines | Reps | Uncached median (ms) | Cached median (ms) | Uncached µs/open | Cached µs/open | Speedup | Result |\n"
    printf "|---:|---:|---:|---:|---:|---:|---:|---:|---:|---:|:---|\n"
    for (i = 1; i <= rows; i++) {
        print line[i]
    }
}
