window.BENCHMARK_DATA = {
  "lastUpdate": 1797611523579,
  "repoUrl": "https://github.com/metacall/plthook",
  "entries": {
    "plthook (ubuntu-latest)": [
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
        "date": 1797491795839,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 42.66,
            "unit": "us/iter",
            "extra": "iterations: 2240\ncpu: 42.66 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 42.213,
            "unit": "us/iter",
            "extra": "iterations: 2379\ncpu: 42.209 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 42.076,
            "unit": "us/iter",
            "extra": "iterations: 2380\ncpu: 42.071 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 169.76,
            "unit": "ns/iter",
            "extra": "iterations: 593978\ncpu: 169.761 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 22.731,
            "unit": "ns/iter",
            "extra": "iterations: 4655611\ncpu: 22.729 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5100.979,
            "unit": "ns/iter",
            "extra": "iterations: 19962\ncpu: 5097.487 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5461.813,
            "unit": "ns/iter",
            "extra": "iterations: 18436\ncpu: 5460.458 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.181,
            "unit": "ms/iter",
            "extra": "iterations: 549\ncpu: 0.181 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 29.708,
            "unit": "ms/iter",
            "extra": "iterations: 4\ncpu: 29.706 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 424.42,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 424.416 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 6623.747,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 6623.159 ms\nthreads: 1"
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
        "date": 1797494861544,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 34.433,
            "unit": "us/iter",
            "extra": "iterations: 2904\ncpu: 34.428 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 34.328,
            "unit": "us/iter",
            "extra": "iterations: 2909\ncpu: 34.327 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 34.468,
            "unit": "us/iter",
            "extra": "iterations: 2909\ncpu: 34.464 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 126.814,
            "unit": "ns/iter",
            "extra": "iterations: 796955\ncpu: 126.814 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 16.551,
            "unit": "ns/iter",
            "extra": "iterations: 6180312\ncpu: 16.549 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 4370.774,
            "unit": "ns/iter",
            "extra": "iterations: 22952\ncpu: 4369.973 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 4660.37,
            "unit": "ns/iter",
            "extra": "iterations: 21439\ncpu: 4658.469 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.147,
            "unit": "ms/iter",
            "extra": "iterations: 681\ncpu: 0.147 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 23.374,
            "unit": "ms/iter",
            "extra": "iterations: 5\ncpu: 23.351 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 333.49,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 333.457 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 5241.077,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 5240.677 ms\nthreads: 1"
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
        "date": 1797578098667,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 21.139,
            "unit": "us/iter",
            "extra": "iterations: 4675\ncpu: 21.139 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 20.817,
            "unit": "us/iter",
            "extra": "iterations: 4836\ncpu: 20.816 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 20.828,
            "unit": "us/iter",
            "extra": "iterations: 4810\ncpu: 20.828 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 164.791,
            "unit": "ns/iter",
            "extra": "iterations: 611140\ncpu: 164.792 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 20.922,
            "unit": "ns/iter",
            "extra": "iterations: 4837651\ncpu: 20.921 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 5330.707,
            "unit": "ns/iter",
            "extra": "iterations: 18801\ncpu: 5328.412 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5652.116,
            "unit": "ns/iter",
            "extra": "iterations: 17685\ncpu: 5651.006 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.093,
            "unit": "ms/iter",
            "extra": "iterations: 1077\ncpu: 0.093 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 14.881,
            "unit": "ms/iter",
            "extra": "iterations: 7\ncpu: 14.879 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 213.453,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 213.428 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 3409.027,
            "unit": "ms/iter",
            "extra": "iterations: 1\ncpu: 3408.87 ms\nthreads: 1"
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
        "date": 1797611523570,
        "tool": "googlecpp",
        "benches": [
          {
            "name": "open/executable",
            "value": 0.356,
            "unit": "us/iter",
            "extra": "iterations: 281711\ncpu: 0.356 us\nthreads: 1"
          },
          {
            "name": "open/by_handle",
            "value": 0.166,
            "unit": "us/iter",
            "extra": "iterations: 607041\ncpu: 0.166 us\nthreads: 1"
          },
          {
            "name": "open/by_address",
            "value": 0.17,
            "unit": "us/iter",
            "extra": "iterations: 588532\ncpu: 0.17 us\nthreads: 1"
          },
          {
            "name": "enum/executable",
            "value": 157.435,
            "unit": "ns/iter",
            "extra": "iterations: 640681\ncpu: 157.433 ns\nthreads: 1"
          },
          {
            "name": "enum/library",
            "value": 23.762,
            "unit": "ns/iter",
            "extra": "iterations: 4397213\ncpu: 23.761 ns\nthreads: 1"
          },
          {
            "name": "replace/first",
            "value": 4913.415,
            "unit": "ns/iter",
            "extra": "iterations: 20371\ncpu: 4913.021 ns\nthreads: 1"
          },
          {
            "name": "replace/last",
            "value": 5266.383,
            "unit": "ns/iter",
            "extra": "iterations: 19103\ncpu: 5266.338 ns\nthreads: 1"
          },
          {
            "name": "open_all/libs:0",
            "value": 0.05,
            "unit": "ms/iter",
            "extra": "iterations: 1993\ncpu: 0.05 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:64",
            "value": 0.463,
            "unit": "ms/iter",
            "extra": "iterations: 216\ncpu: 0.463 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:256",
            "value": 1.781,
            "unit": "ms/iter",
            "extra": "iterations: 57\ncpu: 1.781 ms\nthreads: 1"
          },
          {
            "name": "open_all/libs:1024",
            "value": 8.05,
            "unit": "ms/iter",
            "extra": "iterations: 13\ncpu: 8.049 ms\nthreads: 1"
          }
        ]
      }
    ]
  }
}