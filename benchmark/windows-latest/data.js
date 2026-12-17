window.BENCHMARK_DATA = {
  "lastUpdate": 1797494861809,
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
          "id": "939c205952bc0c7f3c02ce80f3abb2f3d38676f5",
          "message": "ci: keep a history of the benchmarks and compare pull requests with it.\n\nOn pushes to master, a publish job stores the results of each platform\nwith github-action-benchmark in benchmark/<os> of the gh-pages branch:\ndata.js keeps every run and index.html charts each case over time. It\ncreates the branch on the first run, stores what is available even if a\nbenchmark failed, and pushes once at the end, with write access only in\nthat job.\n\nOn pull requests, each benchmark job compares its results with the last\nones of master in that history and writes the comparison to the job\nsummary, flagging a case more than twice as slow without failing and\nwithout storing anything.",
          "timestamp": "2026-12-17T08:00:51+01:00",
          "tree_id": "df53429ce1f62ab858eadd8ee351a066bc953de7",
          "url": "https://github.com/metacall/plthook/commit/939c205952bc0c7f3c02ce80f3abb2f3d38676f5"
        },
        "date": 1797492779230,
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
      }
    ]
  }
}