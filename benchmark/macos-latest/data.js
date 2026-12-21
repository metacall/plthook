window.BENCHMARK_DATA = {
  "lastUpdate": 1797875625640,
  "repoUrl": "https://github.com/metacall/plthook",
  "entries": {
    "plthook (macos-latest)": [
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "d420a38340ad1d2f980dc66e522edad186561df3",
          "message": "ci: do not store the benchmark results of a commit twice.\n\nRe-running the failed jobs of a run also runs the publish job again,\nwith every result of the run, and github-action-benchmark appends a\nresult even if its commit is already stored. Each re-run of a cancelled\nmacOS job stored the Ubuntu and Windows results once more.\n\nLook for the commit in benchmark/<os>/data.js before storing, and store\nonly the platforms that do not have it yet.",
          "timestamp": "2026-12-17T08:47:21+01:00",
          "tree_id": "5ca65ef1e0b1425f1ba609587136a4e3627393fe",
          "url": "https://github.com/metacall/plthook/commit/d420a38340ad1d2f980dc66e522edad186561df3"
        },
        "date": 1797568637577,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 131.153,
            "unit": "us/iter",
            "extra": "iterations: 1348\ncpu: 105.559 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 146.179,
            "unit": "us/iter",
            "extra": "iterations: 809\ncpu: 138.978 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 76.544,
            "unit": "us/iter",
            "extra": "iterations: 1580\ncpu: 75.086 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 621.381,
            "unit": "ns/iter",
            "extra": "iterations: 212776\ncpu: 615.248 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 29.552,
            "unit": "ns/iter",
            "extra": "iterations: 3626076\ncpu: 28.352 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 3903.168,
            "unit": "ns/iter",
            "extra": "iterations: 31725\ncpu: 3856.422 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 3575.562,
            "unit": "ns/iter",
            "extra": "iterations: 29135\ncpu: 3569.59 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.13,
            "unit": "ms/iter",
            "extra": "iterations: 784\ncpu: 0.13 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 16.499,
            "unit": "ms/iter",
            "extra": "iterations: 8\ncpu: 16.448 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 265.868,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 263.467 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 4084.603,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 4014.389 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "5f5e38320ca2d239604628d6824e4899da3e4dab",
          "message": "osx: scan only the memory regions of the slots when opening an image.\n\nset_mem_prot walked every region of the process with vm_region_64 from\naddress 0 to keep the ones overlapping [start, end) of the slots, so\neach open was linear in the regions of the process and opening N images\nquadratic. Start at start, where vm_region_64 returns the region that\ncontains it or the next one, and stop at the first region past end. The\nregions kept are the same.",
          "timestamp": "2026-12-18T06:50:15+01:00",
          "tree_id": "20cbc2a519bab866dd61711157acafddd6485442",
          "url": "https://github.com/metacall/plthook/commit/5f5e38320ca2d239604628d6824e4899da3e4dab"
        },
        "date": 1797578098838,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 21.887,
            "unit": "us/iter",
            "extra": "iterations: 4757\ncpu: 21.823 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 62.93,
            "unit": "us/iter",
            "extra": "iterations: 1746\ncpu: 62.636 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 14.37,
            "unit": "us/iter",
            "extra": "iterations: 5906\ncpu: 14.248 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 713.063,
            "unit": "ns/iter",
            "extra": "iterations: 189484\ncpu: 686.897 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 25.222,
            "unit": "ns/iter",
            "extra": "iterations: 3405067\ncpu: 24.75 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2995.729,
            "unit": "ns/iter",
            "extra": "iterations: 29503\ncpu: 2976.477 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 4572.814,
            "unit": "ns/iter",
            "extra": "iterations: 35467\ncpu: 4346.209 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.044,
            "unit": "ms/iter",
            "extra": "iterations: 2897\ncpu: 0.043 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 1.523,
            "unit": "ms/iter",
            "extra": "iterations: 90\ncpu: 1.512 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 10.976,
            "unit": "ms/iter",
            "extra": "iterations: 13\ncpu: 10.742 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 118.502,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 118.075 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "7f223cf32092805ceff53ca9a4df3bea6ed107ac",
          "message": "doc: rewrite the README and add a changelog and contributing guide.\n\nThe README describes the features, the usage and the API, lists each\nsupported platform on its own line, links the benchmark charts, the\nprojects that use plthook, and names the maintainer of this fork.\n\nCHANGELOG.md records the changes of each release from 0.3.0, and\nCONTRIBUTING.md how to build and run the tests and benchmarks on each\nplatform.\n\nThe figures are SVG generated by images/figures.py, which replaces the\nDia sources and the PNG exports.",
          "timestamp": "2026-12-18T17:22:58+01:00",
          "tree_id": "d31540cb377700485bd64f45e573a9e670da7e97",
          "url": "https://github.com/metacall/plthook/commit/7f223cf32092805ceff53ca9a4df3bea6ed107ac"
        },
        "date": 1797611523762,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 24.024,
            "unit": "us/iter",
            "extra": "iterations: 5720\ncpu: 21.908 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 60.979,
            "unit": "us/iter",
            "extra": "iterations: 1755\ncpu: 60.739 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 13.868,
            "unit": "us/iter",
            "extra": "iterations: 7553\ncpu: 13.783 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 434.54,
            "unit": "ns/iter",
            "extra": "iterations: 247363\ncpu: 433.715 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 24.004,
            "unit": "ns/iter",
            "extra": "iterations: 4941689\ncpu: 23.561 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2748.079,
            "unit": "ns/iter",
            "extra": "iterations: 36563\ncpu: 2719.717 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2693.465,
            "unit": "ns/iter",
            "extra": "iterations: 34505\ncpu: 2668.106 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.033,
            "unit": "ms/iter",
            "extra": "iterations: 3285\ncpu: 0.032 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 1.059,
            "unit": "ms/iter",
            "extra": "iterations: 98\ncpu: 1.057 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 7.051,
            "unit": "ms/iter",
            "extra": "iterations: 17\ncpu: 6.713 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 86.001,
            "unit": "ms/iter",
            "extra": "iterations: 2\ncpu: 85.886 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "31fc2dbbc8c5305a31b39d6bcaddbefe2c0876c9",
          "message": "test: build the prot test on macOS, Haiku and Cygwin.\n\nThe list of memory regions is only read on Linux and the BSDs, and\nmacOS and Haiku ask for the region of each address, so the list was\nunused there. Define it only where it is read.\n\nlibtest on Cygwin exported only the symbol of libtest.def, which lists\nonly the one exported by ordinal: _WIN32 is not defined there, so the\nother symbols were not marked dllexport. Mark them on Cygwin too.",
          "timestamp": "2026-12-18T17:59:23+01:00",
          "tree_id": "dec9cc88b58ce127889e52f7abd58eac14b87d81",
          "url": "https://github.com/metacall/plthook/commit/31fc2dbbc8c5305a31b39d6bcaddbefe2c0876c9"
        },
        "date": 1797618066682,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 47.273,
            "unit": "us/iter",
            "extra": "iterations: 3163\ncpu: 43.143 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 95.715,
            "unit": "us/iter",
            "extra": "iterations: 1149\ncpu: 93.814 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 26.375,
            "unit": "us/iter",
            "extra": "iterations: 5298\ncpu: 25.989 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 533.337,
            "unit": "ns/iter",
            "extra": "iterations: 140819\ncpu: 524.063 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 33.088,
            "unit": "ns/iter",
            "extra": "iterations: 3832593\ncpu: 32.402 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5185.449,
            "unit": "ns/iter",
            "extra": "iterations: 34128\ncpu: 4947.199 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5172.824,
            "unit": "ns/iter",
            "extra": "iterations: 15293\ncpu: 5062.905 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.054,
            "unit": "ms/iter",
            "extra": "iterations: 2252\ncpu: 0.054 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 2.395,
            "unit": "ms/iter",
            "extra": "iterations: 92\ncpu: 2.373 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 14.719,
            "unit": "ms/iter",
            "extra": "iterations: 10\ncpu: 14.087 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 117.726,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 117.589 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "7854099+viferga@users.noreply.github.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "noreply@github.com",
            "name": "GitHub",
            "username": "web-flow"
          },
          "distinct": true,
          "id": "5d4ff16653089601a2218b069e5a4f48bbda158a",
          "message": "Update run-tests.yml",
          "timestamp": "2026-12-19T08:43:39+01:00",
          "tree_id": "a671ce83367e26bfe70f89991ac2a089e9da351f",
          "url": "https://github.com/metacall/plthook/commit/5d4ff16653089601a2218b069e5a4f48bbda158a"
        },
        "date": 1797677360271,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 20.204,
            "unit": "us/iter",
            "extra": "iterations: 5181\ncpu: 20.098 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 55.427,
            "unit": "us/iter",
            "extra": "iterations: 1806\ncpu: 55.265 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 15.252,
            "unit": "us/iter",
            "extra": "iterations: 6497\ncpu: 14.641 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 486.413,
            "unit": "ns/iter",
            "extra": "iterations: 191880\ncpu: 485.178 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 23.278,
            "unit": "ns/iter",
            "extra": "iterations: 4612807\ncpu: 23.261 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2925.036,
            "unit": "ns/iter",
            "extra": "iterations: 31375\ncpu: 2922.9 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2764.698,
            "unit": "ns/iter",
            "extra": "iterations: 36349\ncpu: 2759.746 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.034,
            "unit": "ms/iter",
            "extra": "iterations: 3065\ncpu: 0.034 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 1.153,
            "unit": "ms/iter",
            "extra": "iterations: 93\ncpu: 1.152 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 7.18,
            "unit": "ms/iter",
            "extra": "iterations: 14\ncpu: 7.168 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 99.458,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 99.35 ms\nthreads: 1"
          }
        ]
      },
      {
        "commit": {
          "author": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "committer": {
            "email": "vic798@gmail.com",
            "name": "Vicente Eduardo Ferrer Garcia",
            "username": "viferga"
          },
          "distinct": true,
          "id": "4be3695114dc8dae57df4a3cee929684f9a6c832",
          "message": "test: run the tests on Cygwin as on Windows.\n\nCygwin builds the test with plthook_win32.c, but does not define _WIN32: testprog looked for libtest.so and left out the PE hooks. Check for __CYGWIN__ too, and enable the Cygwin test step again.",
          "timestamp": "2026-12-21T18:16:05+01:00",
          "tree_id": "8c55ff3f5280eae20f28df4bf1a44d2281b0296c",
          "url": "https://github.com/metacall/plthook/commit/4be3695114dc8dae57df4a3cee929684f9a6c832"
        },
        "date": 1797875625615,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 35.996,
            "unit": "us/iter",
            "extra": "iterations: 4368\ncpu: 35.379 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 104.286,
            "unit": "us/iter",
            "extra": "iterations: 1274\ncpu: 103.589 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 25.792,
            "unit": "us/iter",
            "extra": "iterations: 4122\ncpu: 25.669 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 799.39,
            "unit": "ns/iter",
            "extra": "iterations: 148751\ncpu: 788.156 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 34.124,
            "unit": "ns/iter",
            "extra": "iterations: 2866463\ncpu: 33.947 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5592.959,
            "unit": "ns/iter",
            "extra": "iterations: 24032\ncpu: 4963.59 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 4475.032,
            "unit": "ns/iter",
            "extra": "iterations: 25152\ncpu: 4143.408 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.086,
            "unit": "ms/iter",
            "extra": "iterations: 1701\ncpu: 0.067 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 2.577,
            "unit": "ms/iter",
            "extra": "iterations: 52\ncpu: 2.375 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 13.597,
            "unit": "ms/iter",
            "extra": "iterations: 10\ncpu: 13.163 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 156.68,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 156.234 ms\nthreads: 1"
          }
        ]
      }
    ]
  }
}