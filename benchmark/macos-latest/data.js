window.BENCHMARK_DATA = {
  "lastUpdate": 1797578098847,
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
      }
    ]
  }
}