window.BENCHMARK_DATA = {
  "lastUpdate": 1797973991483,
  "repoUrl": "https://github.com/metacall/plthook",
  "entries": {
    "plthook (windows-latest)": [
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
          "id": "939c205952bc0c7f3c02ce80f3abb2f3d38676f5",
          "message": "ci: keep a history of the benchmarks and compare pull requests with it.\n\nOn pushes to master, a publish job stores the results of each platform\nwith github-action-benchmark in benchmark/<os> of the gh-pages branch:\ndata.js keeps every run and index.html charts each case over time. It\ncreates the branch on the first run, stores what is available even if a\nbenchmark failed, and pushes once at the end, with write access only in\nthat job.\n\nOn pull requests, each benchmark job compares its results with the last\nones of master in that history and writes the comparison to the job\nsummary, flagging a case more than twice as slow without failing and\nwithout storing anything.",
          "timestamp": "2026-12-17T08:00:51+01:00",
          "tree_id": "df53429ce1f62ab858eadd8ee351a066bc953de7",
          "url": "https://github.com/metacall/plthook/commit/939c205952bc0c7f3c02ce80f3abb2f3d38676f5"
        },
        "date": 1797491796023,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.314,
            "unit": "us/iter",
            "extra": "iterations: 312552\ncpu: 0.3 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.13,
            "unit": "us/iter",
            "extra": "iterations: 864103\ncpu: 0.127 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.134,
            "unit": "us/iter",
            "extra": "iterations: 739334\ncpu: 0.127 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 185.517,
            "unit": "ns/iter",
            "extra": "iterations: 549427\ncpu: 199.071 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 53.211,
            "unit": "ns/iter",
            "extra": "iterations: 2183629\ncpu: 50.089 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2486.711,
            "unit": "ns/iter",
            "extra": "iterations: 45015\ncpu: 2429.746 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2695.164,
            "unit": "ns/iter",
            "extra": "iterations: 40243\ncpu: 2329.598 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.038,
            "unit": "ms/iter",
            "extra": "iterations: 3175\ncpu: 0.034 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.05,
            "unit": "ms/iter",
            "extra": "iterations: 2036\ncpu: 0.054 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.091,
            "unit": "ms/iter",
            "extra": "iterations: 1124\ncpu: 0.097 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.442,
            "unit": "ms/iter",
            "extra": "iterations: 228\ncpu: 0.411 ms\nthreads: 1"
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
          "id": "d420a38340ad1d2f980dc66e522edad186561df3",
          "message": "ci: do not store the benchmark results of a commit twice.\n\nRe-running the failed jobs of a run also runs the publish job again,\nwith every result of the run, and github-action-benchmark appends a\nresult even if its commit is already stored. Each re-run of a cancelled\nmacOS job stored the Ubuntu and Windows results once more.\n\nLook for the commit in benchmark/<os>/data.js before storing, and store\nonly the platforms that do not have it yet.",
          "timestamp": "2026-12-17T08:47:21+01:00",
          "tree_id": "5ca65ef1e0b1425f1ba609587136a4e3627393fe",
          "url": "https://github.com/metacall/plthook/commit/d420a38340ad1d2f980dc66e522edad186561df3"
        },
        "date": 1797494861798,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.166,
            "unit": "us/iter",
            "extra": "iterations: 641248\ncpu: 0.171 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.066,
            "unit": "us/iter",
            "extra": "iterations: 1516903\ncpu: 0.062 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.073,
            "unit": "us/iter",
            "extra": "iterations: 1320356\ncpu: 0.071 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 108.091,
            "unit": "ns/iter",
            "extra": "iterations: 995223\ncpu: 109.9 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 36.001,
            "unit": "ns/iter",
            "extra": "iterations: 3078723\ncpu: 35.526 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 1247.569,
            "unit": "ns/iter",
            "extra": "iterations: 79497\ncpu: 1179.29 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 1447.23,
            "unit": "ns/iter",
            "extra": "iterations: 73769\ncpu: 1482.669 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.013,
            "unit": "ms/iter",
            "extra": "iterations: 7630\ncpu: 0.014 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.024,
            "unit": "ms/iter",
            "extra": "iterations: 4137\ncpu: 0.023 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.044,
            "unit": "ms/iter",
            "extra": "iterations: 2277\ncpu: 0.048 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.237,
            "unit": "ms/iter",
            "extra": "iterations: 442\ncpu: 0.247 ms\nthreads: 1"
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
        "date": 1797578099005,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.336,
            "unit": "us/iter",
            "extra": "iterations: 276638\ncpu: 0.339 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.137,
            "unit": "us/iter",
            "extra": "iterations: 861703\ncpu: 0.127 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.185,
            "unit": "us/iter",
            "extra": "iterations: 685200\ncpu: 0.137 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 195.987,
            "unit": "ns/iter",
            "extra": "iterations: 539969\ncpu: 202.558 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 46.595,
            "unit": "ns/iter",
            "extra": "iterations: 2166561\ncpu: 43.271 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2206.25,
            "unit": "ns/iter",
            "extra": "iterations: 45409\ncpu: 2408.663 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2488.012,
            "unit": "ns/iter",
            "extra": "iterations: 40340\ncpu: 2711.329 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.028,
            "unit": "ms/iter",
            "extra": "iterations: 3630\ncpu: 0.026 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.05,
            "unit": "ms/iter",
            "extra": "iterations: 2034\ncpu: 0.046 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.09,
            "unit": "ms/iter",
            "extra": "iterations: 1121\ncpu: 0.084 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.436,
            "unit": "ms/iter",
            "extra": "iterations: 231\ncpu: 0.406 ms\nthreads: 1"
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
        "date": 1797611523962,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.317,
            "unit": "us/iter",
            "extra": "iterations: 318673\ncpu: 0.343 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.122,
            "unit": "us/iter",
            "extra": "iterations: 829874\ncpu: 0.132 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.14,
            "unit": "us/iter",
            "extra": "iterations: 719842\ncpu: 0.13 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 183.105,
            "unit": "ns/iter",
            "extra": "iterations: 549011\ncpu: 170.762 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 46.045,
            "unit": "ns/iter",
            "extra": "iterations: 2190754\ncpu: 42.793 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2296.371,
            "unit": "ns/iter",
            "extra": "iterations: 45519\ncpu: 2402.843 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2508.52,
            "unit": "ns/iter",
            "extra": "iterations: 40245\ncpu: 2717.729 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.028,
            "unit": "ms/iter",
            "extra": "iterations: 3622\ncpu: 0.026 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.05,
            "unit": "ms/iter",
            "extra": "iterations: 2037\ncpu: 0.054 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.091,
            "unit": "ms/iter",
            "extra": "iterations: 1104\ncpu: 0.099 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.435,
            "unit": "ms/iter",
            "extra": "iterations: 229\ncpu: 0.409 ms\nthreads: 1"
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
        "date": 1797614517423,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.315,
            "unit": "us/iter",
            "extra": "iterations: 310677\ncpu: 0.302 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.117,
            "unit": "us/iter",
            "extra": "iterations: 857799\ncpu: 0.109 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.131,
            "unit": "us/iter",
            "extra": "iterations: 757963\ncpu: 0.144 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 183.287,
            "unit": "ns/iter",
            "extra": "iterations: 538892\ncpu: 173.968 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 46.208,
            "unit": "ns/iter",
            "extra": "iterations: 2178913\ncpu: 50.197 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 2212.304,
            "unit": "ns/iter",
            "extra": "iterations: 45613\ncpu: 2055.335 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 2498.152,
            "unit": "ns/iter",
            "extra": "iterations: 40369\ncpu: 2322.327 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.027,
            "unit": "ms/iter",
            "extra": "iterations: 3683\ncpu: 0.025 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.05,
            "unit": "ms/iter",
            "extra": "iterations: 2017\ncpu: 0.054 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.092,
            "unit": "ms/iter",
            "extra": "iterations: 1106\ncpu: 0.099 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.44,
            "unit": "ms/iter",
            "extra": "iterations: 228\ncpu: 0.411 ms\nthreads: 1"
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
        "date": 1797677360411,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.161,
            "unit": "us/iter",
            "extra": "iterations: 637670\ncpu: 0.172 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.064,
            "unit": "us/iter",
            "extra": "iterations: 1581546\ncpu: 0.059 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.077,
            "unit": "us/iter",
            "extra": "iterations: 1297728\ncpu: 0.072 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 105.208,
            "unit": "ns/iter",
            "extra": "iterations: 990109\ncpu: 110.468 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 35.594,
            "unit": "ns/iter",
            "extra": "iterations: 2995681\ncpu: 36.511 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 1241.039,
            "unit": "ns/iter",
            "extra": "iterations: 80798\ncpu: 1160.301 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 1399.172,
            "unit": "ns/iter",
            "extra": "iterations: 74836\ncpu: 1461.529 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.013,
            "unit": "ms/iter",
            "extra": "iterations: 7460\ncpu: 0.013 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.024,
            "unit": "ms/iter",
            "extra": "iterations: 4323\ncpu: 0.022 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.042,
            "unit": "ms/iter",
            "extra": "iterations: 2372\ncpu: 0.04 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.235,
            "unit": "ms/iter",
            "extra": "iterations: 438\ncpu: 0.214 ms\nthreads: 1"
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
        "date": 1797875147673,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.162,
            "unit": "us/iter",
            "extra": "iterations: 631294\ncpu: 0.173 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.063,
            "unit": "us/iter",
            "extra": "iterations: 1605128\ncpu: 0.058 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.076,
            "unit": "us/iter",
            "extra": "iterations: 1312400\ncpu: 0.083 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 107.345,
            "unit": "ns/iter",
            "extra": "iterations: 975182\ncpu: 96.136 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 35.029,
            "unit": "ns/iter",
            "extra": "iterations: 2959062\ncpu: 36.963 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 1256.378,
            "unit": "ns/iter",
            "extra": "iterations: 79419\ncpu: 1377.189 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 1396.898,
            "unit": "ns/iter",
            "extra": "iterations: 70800\ncpu: 1324.153 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.013,
            "unit": "ms/iter",
            "extra": "iterations: 7450\ncpu: 0.013 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.024,
            "unit": "ms/iter",
            "extra": "iterations: 4104\ncpu: 0.023 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.045,
            "unit": "ms/iter",
            "extra": "iterations: 2237\ncpu: 0.042 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.237,
            "unit": "ms/iter",
            "extra": "iterations: 422\ncpu: 0.222 ms\nthreads: 1"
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
          "id": "914bbf356189bbd7725d271def4a5e991ae339e4",
          "message": "Ignore the outputs of the tests.",
          "timestamp": "2026-12-21T18:19:39+01:00",
          "tree_id": "2ef97594cfd9181fa278b0188dddea5a104ce5e8",
          "url": "https://github.com/metacall/plthook/commit/914bbf356189bbd7725d271def4a5e991ae339e4"
        },
        "date": 1797973991468,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.261,
            "unit": "us/iter",
            "extra": "iterations: 389065\ncpu: 0.241 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.095,
            "unit": "us/iter",
            "extra": "iterations: 1068708\ncpu: 0.088 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.109,
            "unit": "us/iter",
            "extra": "iterations: 920014\ncpu: 0.102 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 155.541,
            "unit": "ns/iter",
            "extra": "iterations: 628067\ncpu: 149.268 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 41.642,
            "unit": "ns/iter",
            "extra": "iterations: 2459087\ncpu: 44.478 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 1523.879,
            "unit": "ns/iter",
            "extra": "iterations: 66447\ncpu: 1646.049 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 1821.359,
            "unit": "ns/iter",
            "extra": "iterations: 56598\ncpu: 1932.489 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.022,
            "unit": "ms/iter",
            "extra": "iterations: 4600\ncpu: 0.02 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.039,
            "unit": "ms/iter",
            "extra": "iterations: 2590\ncpu: 0.042 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 0.067,
            "unit": "ms/iter",
            "extra": "iterations: 1517\ncpu: 0.072 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 0.452,
            "unit": "ms/iter",
            "extra": "iterations: 228\ncpu: 0.48 ms\nthreads: 1"
          }
        ]
      }
    ]
  }
}